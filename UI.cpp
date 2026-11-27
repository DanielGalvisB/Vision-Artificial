#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>

#pragma comment(lib, "Comdlg32.lib")

using namespace cv;
using namespace std;

enum FuenteEntrada {
    FUENTE_CAMARA = 0,
    FUENTE_VIDEO = 1,
    FUENTE_IMAGEN = 2
};

enum ModoApp {
    MODO_CAMARA_CALIB = 0,
    MODO_FILTROS = 1,
    MODO_HISTOGRAMA = 2,
    MODO_BIN_MORF = 3,
    MODO_SEG_CARAC = 4,
    MODO_AFINES = 5,
    MODO_SCANNER = 6,
    MODO_PLACAS = 7,
    MODO_PAINTER = 8
};

struct EstadoUI {
    int modo = MODO_CAMARA_CALIB;
    int fuente = FUENTE_CAMARA;

    int umbral = 120;
    int kernel = 5;
    int iterErosion = 1;
    int iterDilatacion = 1;
    int areaMinima = 800;

    bool pausa = false;
    bool solicitarCargaImagen = false;
    bool solicitarCargaVideo = false;
    string rutaArchivoActual = "";
    Mat imagenCargada;

    bool modoCalibrado = false;
    bool capturarMuestra = false;
    bool calcularCalib = false;
    bool limpiarLienzo = false;
    double anguloRotacion = 0.0;

    vector<Rect> botonesModos;
    vector<Rect> botonesAccion;

    vector<string> nombresModos = {
        "1. Camara / Calib",
        "2. Filtros",
        "3. Histograma",
        "4. Bin + Morf",
        "5. Seg + Carac",
        "6. Transf. Afines",
        "7. Doc Scanner",
        "8. Detector Placas",
        "9. Virtual Painter"
    };
};

string abrirDialogoArchivo(bool esVideo) {
    OPENFILENAMEA ofn;
    char szFile[260] = { 0 };
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = NULL;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    if (esVideo) {
        ofn.lpstrFilter = "Videos (*.mp4;*.avi;*.mov;*.mkv)\0*.mp4;*.avi;*.mov;*.mkv\0Todos los archivos (*.*)\0*.*\0";
    } else {
        ofn.lpstrFilter = "Imagenes (*.jpg;*.jpeg;*.png;*.bmp)\0*.jpg;*.jpeg;*.png;*.bmp\0Todos los archivos (*.*)\0*.*\0";
    }
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

    if (GetOpenFileNameA(&ofn) == TRUE) {
        return string(ofn.lpstrFile);
    }
    return "";
}

void onMouseUI(int event, int x, int y, int, void* userdata) {
    if (event != EVENT_LBUTTONDOWN) return;
    EstadoUI* ui = static_cast<EstadoUI*>(userdata);

    for (size_t i = 0; i < ui->botonesModos.size(); i++) {
        if (ui->botonesModos[i].contains(Point(x, y))) {
            ui->modo = static_cast<int>(i);
            return;
        }
    }

    for (size_t i = 0; i < ui->botonesAccion.size(); i++) {
        if (ui->botonesAccion[i].contains(Point(x, y))) {
            if (i == 0) ui->fuente = FUENTE_CAMARA;
            else if (i == 1) ui->solicitarCargaVideo = true;
            else if (i == 2) ui->solicitarCargaImagen = true;
            else if (i == 3) ui->pausa = !ui->pausa;
            else if (i == 4) ui->capturarMuestra = true;
            else if (i == 5) ui->calcularCalib = true;
            else if (i == 6) ui->limpiarLienzo = true;
            return;
        }
    }
}

Mat generarPanelHistograma(const Mat& bgr, const Mat& gray, int width, int height) {
    int histSize = 256;
    float range[] = { 0, 256 };
    const float* histRange = { range };

    Mat histGray, eqGray, histEq;
    calcHist(&gray, 1, 0, Mat(), histGray, 1, &histSize, &histRange, true, false);
    equalizeHist(gray, eqGray);
    calcHist(&eqGray, 1, 0, Mat(), histEq, 1, &histSize, &histRange, true, false);

    int hPlot = height / 2 - 20;
    int wPlot = width / 2 - 20;
    normalize(histGray, histGray, 0, hPlot - 20, NORM_MINMAX);
    normalize(histEq, histEq, 0, hPlot - 20, NORM_MINMAX);

    Mat canvas(height, width, CV_8UC3, Scalar(24, 26, 32));

    Mat origRes, eqColor, eqRes;
    cvtColor(eqGray, eqColor, COLOR_GRAY2BGR);
    resize(bgr, origRes, Size(wPlot, hPlot));
    resize(eqColor, eqRes, Size(wPlot, hPlot));
    origRes.copyTo(canvas(Rect(10, 10, wPlot, hPlot)));
    eqRes.copyTo(canvas(Rect(width / 2 + 10, 10, wPlot, hPlot)));

    putText(canvas, "Original", Point(20, 32), FONT_HERSHEY_SIMPLEX, 0.55, Scalar(0, 255, 255), 2);
    putText(canvas, "Ecualizada (equalizeHist)", Point(width / 2 + 20, 32), FONT_HERSHEY_SIMPLEX, 0.55, Scalar(0, 255, 150), 2);

    int baseY = height - 15;
    int binW = max(1, wPlot / histSize);

    for (int i = 1; i < histSize; i++) {
        line(canvas,
            Point(10 + binW * (i - 1), baseY - cvRound(histGray.at<float>(i - 1))),
            Point(10 + binW * i, baseY - cvRound(histGray.at<float>(i))),
            Scalar(0, 200, 255), 2);

        line(canvas,
            Point(width / 2 + 10 + binW * (i - 1), baseY - cvRound(histEq.at<float>(i - 1))),
            Point(width / 2 + 10 + binW * i, baseY - cvRound(histEq.at<float>(i))),
            Scalar(0, 255, 140), 2);
    }

    putText(canvas, "Histograma Original", Point(20, height / 2 + 15), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(220, 220, 220), 1);
    putText(canvas, "Histograma Ecualizado", Point(width / 2 + 20, height / 2 + 15), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(220, 220, 220), 1);

    return canvas;
}

vector<Point> ordenarPuntosDocumento(vector<Point> pts) {
    vector<Point> ordenados(4);
    vector<int> sumas, restas;
    for (const auto& p : pts) {
        sumas.push_back(p.x + p.y);
        restas.push_back(p.y - p.x);
    }
    ordenados[0] = pts[min_element(sumas.begin(), sumas.end()) - sumas.begin()];
    ordenados[3] = pts[max_element(sumas.begin(), sumas.end()) - sumas.begin()];
    ordenados[1] = pts[min_element(restas.begin(), restas.end()) - restas.begin()];
    ordenados[2] = pts[max_element(restas.begin(), restas.end()) - restas.begin()];
    return ordenados;
}

void dibujarInterfaz(Mat& lienzo, EstadoUI& ui, const string& infoEstado) {
    int panelW = 240;
    Mat compuesto(lienzo.rows + 45, lienzo.cols + panelW, CV_8UC3, Scalar(22, 24, 30));

    lienzo.copyTo(compuesto(Rect(panelW, 0, lienzo.cols, lienzo.rows)));

    rectangle(compuesto, Rect(0, 0, panelW, compuesto.rows), Scalar(30, 33, 42), FILLED);
    putText(compuesto, "VISION ARTIFICIAL", Point(16, 24), FONT_HERSHEY_SIMPLEX, 0.55, Scalar(255, 255, 255), 2);
    putText(compuesto, "OpenCV C++ UI Lab", Point(16, 40), FONT_HERSHEY_SIMPLEX, 0.39, Scalar(150, 170, 200), 1);

    ui.botonesModos.clear();
    int btnY = 48;
    int btnH = 29;
    for (size_t i = 0; i < ui.nombresModos.size(); i++) {
        Rect r(14, btnY, panelW - 28, btnH);
        ui.botonesModos.push_back(r);

        bool activo = (ui.modo == static_cast<int>(i));
        Scalar colorBtn = activo ? Scalar(180, 105, 25) : Scalar(48, 52, 66);
        rectangle(compuesto, r, colorBtn, FILLED);
        rectangle(compuesto, r, activo ? Scalar(255, 210, 90) : Scalar(90, 95, 115), 1);

        putText(compuesto, ui.nombresModos[i], Point(r.x + 10, r.y + 19),
            FONT_HERSHEY_SIMPLEX, 0.43, Scalar(255, 255, 255), activo ? 2 : 1);
        btnY += btnH + 4;
    }

    ui.botonesAccion.clear();
    vector<string> acciones = {
        "Fuente: Camara Vivo",
        "Cargar Video...",
        "Cargar Imagen...",
        ui.pausa ? "Reanudar" : "Pausar",
        "Capturar Tablero",
        "Calibrar Camara",
        "Limpiar Painter"
    };

    btnY += 6;
    for (size_t i = 0; i < acciones.size(); i++) {
        Rect r(14, btnY, panelW - 28, 25);
        ui.botonesAccion.push_back(r);

        Scalar c = Scalar(58, 62, 78);
        if (i == 0 && ui.fuente == FUENTE_CAMARA) c = Scalar(40, 130, 180);
        if (i == 1 && ui.fuente == FUENTE_VIDEO) c = Scalar(40, 145, 110);
        if (i == 2 && ui.fuente == FUENTE_IMAGEN) c = Scalar(140, 80, 180);
        if (i == 3 && ui.pausa) c = Scalar(40, 140, 60);

        rectangle(compuesto, r, c, FILLED);
        rectangle(compuesto, r, Scalar(120, 125, 145), 1);
        putText(compuesto, acciones[i], Point(r.x + 10, r.y + 17),
            FONT_HERSHEY_SIMPLEX, 0.39, Scalar(235, 240, 250), 1);
        btnY += 29;
    }

    rectangle(compuesto, Rect(panelW, lienzo.rows, lienzo.cols, 45), Scalar(18, 20, 26), FILLED);
    putText(compuesto, infoEstado, Point(panelW + 14, lienzo.rows + 28),
        FONT_HERSHEY_SIMPLEX, 0.45, Scalar(120, 230, 170), 1);

    lienzo = compuesto;
}

int main() {
    VideoCapture capCamara(0);
    VideoCapture capVideo;
    bool camaraDisponible = capCamara.isOpened();

    EstadoUI ui;
    if (!camaraDisponible) {
        ui.fuente = FUENTE_IMAGEN;
    }

    const string winName = "Entrega Final - Vision Artificial (Imagenes y Videos)";
    namedWindow(winName, WINDOW_AUTOSIZE);
    setMouseCallback(winName, onMouseUI, &ui);

    createTrackbar("Umbral", winName, &ui.umbral, 255);
    createTrackbar("Kernel", winName, &ui.kernel, 21);
    createTrackbar("Erosion", winName, &ui.iterErosion, 8);
    createTrackbar("Dilatacion", winName, &ui.iterDilatacion, 8);
    createTrackbar("Area Min", winName, &ui.areaMinima, 5000);

    Size boardSize(7, 5);
    vector<vector<Point3f>> objectPoints;
    vector<vector<Point2f>> imagePoints;
    vector<Point3f> objp;
    for (int i = 0; i < boardSize.height; i++)
        for (int j = 0; j < boardSize.width; j++)
            objp.push_back(Point3f(j * 25.0f, i * 25.0f, 0.0f));

    Mat cameraMatrix, distCoeffs;
    double rmsError = 0.0;

    vector<vector<int>> trazosPainter;
    vector<vector<int>> rangosHSV = {
        { 85, 100, 100, 135, 255, 255 },
        { 35, 100, 100, 85,  255, 255 }
    };
    vector<Scalar> coloresTrazo = { Scalar(255, 80, 0), Scalar(0, 230, 80) };

    Mat frame, frameHold, gray, vista;
    string infoEstado = "Listo | Selecciona Camara, Video o Imagen y elige un modulo de clase.";

    while (true) {
        if (ui.solicitarCargaImagen) {
            ui.solicitarCargaImagen = false;
            string ruta = abrirDialogoArchivo(false);
            if (!ruta.empty()) {
                Mat img = imread(ruta);
                if (!img.empty()) {
                    resize(img, ui.imagenCargada, Size(800, 560));
                    ui.rutaArchivoActual = ruta;
                    ui.fuente = FUENTE_IMAGEN;
                    infoEstado = "Imagen cargada: " + ruta;
                } else {
                    infoEstado = "No se pudo abrir la imagen seleccionada.";
                }
            }
        }

        if (ui.solicitarCargaVideo) {
            ui.solicitarCargaVideo = false;
            string ruta = abrirDialogoArchivo(true);
            if (!ruta.empty()) {
                capVideo.release();
                if (capVideo.open(ruta)) {
                    ui.rutaArchivoActual = ruta;
                    ui.fuente = FUENTE_VIDEO;
                    ui.pausa = false;
                    infoEstado = "Video cargado: " + ruta;
                } else {
                    infoEstado = "No se pudo abrir el video seleccionado.";
                }
            }
        }

        if (ui.fuente == FUENTE_IMAGEN) {
            if (!ui.imagenCargada.empty()) {
                frame = ui.imagenCargada.clone();
            } else {
                frame = Mat(560, 800, CV_8UC3, Scalar(42, 46, 56));
                circle(frame, Point(250, 280), 90, Scalar(220, 220, 220), FILLED);
                rectangle(frame, Rect(430, 190, 195, 180), Scalar(240, 240, 240), FILLED);
                putText(frame, "Haz clic en 'Cargar Imagen...' o 'Cargar Video...'", Point(130, 55),
                    FONT_HERSHEY_SIMPLEX, 0.62, Scalar(120, 210, 255), 2);
            }
        } else if (ui.fuente == FUENTE_VIDEO) {
            if (capVideo.isOpened()) {
                if (!ui.pausa) {
                    capVideo >> frame;
                    if (frame.empty()) {
                        capVideo.set(CAP_PROP_POS_FRAMES, 0);
                        capVideo >> frame;
                    }
                    if (!frame.empty()) {
                        resize(frame, frame, Size(800, 560));
                        frameHold = frame.clone();
                    }
                } else if (!frameHold.empty()) {
                    frame = frameHold.clone();
                }
            } else {
                ui.fuente = FUENTE_IMAGEN;
                continue;
            }
        } else {
            if (!camaraDisponible) {
                ui.fuente = FUENTE_IMAGEN;
                continue;
            }
            if (!ui.pausa) {
                capCamara >> frame;
                if (frame.empty()) break;
                flip(frame, frame, 1);
                resize(frame, frame, Size(800, 560));
                frameHold = frame.clone();
            } else if (!frameHold.empty()) {
                frame = frameHold.clone();
            }
        }

        if (ui.limpiarLienzo) {
            trazosPainter.clear();
            ui.limpiarLienzo = false;
            infoEstado = "Lienzo de Virtual Painter limpiado.";
        }

        int k = (ui.kernel < 3) ? 3 : (ui.kernel % 2 == 0 ? ui.kernel + 1 : ui.kernel);
        Mat se = getStructuringElement(MORPH_RECT, Size(k, k));
        cvtColor(frame, gray, COLOR_BGR2GRAY);

        if (ui.modo == MODO_CAMARA_CALIB) {
            vista = frame.clone();
            vector<Point2f> corners;
            bool found = findChessboardCorners(gray, boardSize, corners,
                CALIB_CB_ADAPTIVE_THRESH + CALIB_CB_NORMALIZE_IMAGE);

            if (found) {
                cornerSubPix(gray, corners, Size(11, 11), Size(-1, -1),
                    TermCriteria(TermCriteria::EPS + TermCriteria::MAX_ITER, 30, 0.1));
                drawChessboardCorners(vista, boardSize, corners, found);

                if (ui.capturarMuestra) {
                    imagePoints.push_back(corners);
                    objectPoints.push_back(objp);
                    infoEstado = "Muestra capturada (" + to_string(imagePoints.size()) + " guardadas).";
                }
            } else if (ui.capturarMuestra) {
                infoEstado = "No se detecto tablero 7x5 en la vista actual.";
            }
            ui.capturarMuestra = false;

            if (ui.calcularCalib) {
                ui.calcularCalib = false;
                if (imagePoints.size() >= 5) {
                    vector<Mat> rvecs, tvecs;
                    rmsError = calibrateCamera(objectPoints, imagePoints, frame.size(), cameraMatrix, distCoeffs, rvecs, tvecs);
                    ui.modoCalibrado = true;
                    infoEstado = "Calibracion exitosa! Error RMS: " + to_string(rmsError);
                } else {
                    infoEstado = "Se requieren al menos 5 capturas (actual: " + to_string(imagePoints.size()) + ").";
                }
            }

            if (ui.modoCalibrado) {
                Mat corr;
                undistort(frame, corr, cameraMatrix, distCoeffs);
                Mat mitad1, mitad2;
                resize(vista, mitad1, Size(frame.cols / 2, frame.rows));
                resize(corr, mitad2, Size(frame.cols / 2, frame.rows));
                hconcat(mitad1, mitad2, vista);
                putText(vista, "Original", Point(15, 28), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 200, 255), 2);
                putText(vista, "Corregida (Undistort)", Point(frame.cols / 2 + 15, 28), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 120), 2);
            } else {
                string origen = (ui.fuente == FUENTE_IMAGEN) ? "Imagen" : (ui.fuente == FUENTE_VIDEO ? "Video" : "Camara");
                infoEstado = "Fuente: " + origen + " | Tablero 7x5 | Muestras calibracion: " + to_string(imagePoints.size());
            }
        }
        else if (ui.modo == MODO_FILTROS) {
            Mat boxImg, medImg, sobelX, sobelY, absX, absY, sobel, sobelBGR;
            boxFilter(frame, boxImg, -1, Size(k, k));
            medianBlur(frame, medImg, k);

            Sobel(gray, sobelX, CV_16S, 1, 0, 3);
            Sobel(gray, sobelY, CV_16S, 0, 1, 3);
            convertScaleAbs(sobelX, absX);
            convertScaleAbs(sobelY, absY);
            addWeighted(absX, 0.5, absY, 0.5, 0, sobel);
            cvtColor(sobel, sobelBGR, COLOR_GRAY2BGR);

            putText(boxImg, "2. Filtro Caja (k=" + to_string(k) + ")", Point(12, 28), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 255), 2);
            putText(medImg, "3. Filtro Mediana (k=" + to_string(k) + ")", Point(12, 28), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 255), 2);
            putText(sobelBGR, "4. Filtro Sobel (Bordes)", Point(12, 28), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 255), 2);

            Mat origTag = frame.clone();
            putText(origTag, "1. Original", Point(12, 28), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 255), 2);

            Mat top, bot;
            hconcat(origTag, boxImg, top);
            hconcat(medImg, sobelBGR, bot);
            vconcat(top, bot, vista);
            resize(vista, vista, frame.size());
            infoEstado = "Filtros Espaciales | Kernel: " + to_string(k) + "x" + to_string(k);
        }
        else if (ui.modo == MODO_HISTOGRAMA) {
            vista = generarPanelHistograma(frame, gray, frame.cols, frame.rows);
            infoEstado = "Histograma Escala de Grises vs. Ecualizacion (equalizeHist).";
        }
        else if (ui.modo == MODO_BIN_MORF) {
            Mat bin, ero, dil;
            threshold(gray, bin, ui.umbral, 255, THRESH_BINARY);
            erode(bin, ero, se, Point(-1, -1), ui.iterErosion);
            dilate(ero, dil, se, Point(-1, -1), ui.iterDilatacion);

            Mat binBGR, eroBGR, dilBGR, otsuBin, otsuBGR;
            threshold(gray, otsuBin, 0, 255, THRESH_BINARY | THRESH_OTSU);

            cvtColor(bin, binBGR, COLOR_GRAY2BGR);
            cvtColor(otsuBin, otsuBGR, COLOR_GRAY2BGR);
            cvtColor(ero, eroBGR, COLOR_GRAY2BGR);
            cvtColor(dil, dilBGR, COLOR_GRAY2BGR);

            putText(binBGR, "1. Binarizacion (Umbral=" + to_string(ui.umbral) + ")", Point(12, 28), FONT_HERSHEY_SIMPLEX, 0.58, Scalar(0, 220, 255), 2);
            putText(otsuBGR, "2. Binarizacion Otsu", Point(12, 28), FONT_HERSHEY_SIMPLEX, 0.58, Scalar(0, 220, 255), 2);
            putText(eroBGR, "3. Erosion (iter=" + to_string(ui.iterErosion) + ")", Point(12, 28), FONT_HERSHEY_SIMPLEX, 0.58, Scalar(0, 255, 140), 2);
            putText(dilBGR, "4. Dilatacion (iter=" + to_string(ui.iterDilatacion) + ")", Point(12, 28), FONT_HERSHEY_SIMPLEX, 0.58, Scalar(0, 255, 140), 2);

            Mat top, bot;
            hconcat(binBGR, otsuBGR, top);
            hconcat(eroBGR, dilBGR, bot);
            vconcat(top, bot, vista);
            resize(vista, vista, frame.size());
            infoEstado = "Binarizacion + Morfologia | Umbral: " + to_string(ui.umbral) + " | Kernel: " + to_string(k);
        }
        else if (ui.modo == MODO_SEG_CARAC) {
            Mat bin, ero, dil;
            threshold(gray, bin, ui.umbral, 255, THRESH_BINARY);
            erode(bin, ero, se, Point(-1, -1), ui.iterErosion);
            dilate(ero, dil, se, Point(-1, -1), ui.iterDilatacion);

            vista = frame.clone();
            vector<vector<Point>> contornos;
            findContours(dil, contornos, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

            int detectados = 0;
            double minA = max(100, ui.areaMinima);

            for (size_t i = 0; i < contornos.size(); i++) {
                double area = contourArea(contornos[i]);
                if (area < minA) continue;

                double perimetro = arcLength(contornos[i], true);
                Moments m = moments(contornos[i]);
                Point centro(m.m00 != 0 ? int(m.m10 / m.m00) : 0, m.m00 != 0 ? int(m.m01 / m.m00) : 0);
                Rect box = boundingRect(contornos[i]);

                detectados++;
                drawContours(vista, contornos, (int)i, Scalar(255, 180, 0), 2);
                rectangle(vista, box, Scalar(0, 255, 0), 2);
                circle(vista, centro, 5, Scalar(0, 0, 255), FILLED);

                string tag = "ID:" + to_string(detectados) + " A:" + to_string((int)area) + " P:" + to_string((int)perimetro);
                putText(vista, tag, Point(box.x, max(20, box.y - 6)), FONT_HERSHEY_SIMPLEX, 0.45, Scalar(255, 255, 0), 1);
            }
            infoEstado = "Segmentacion y Caracterizacion | Objetos: " + to_string(detectados) + " (Area min: " + to_string((int)minA) + ")";
        }
        else if (ui.modo == MODO_AFINES) {
            Mat reflected, rotated, sheared;

            Mat Mx = (Mat_<double>(2, 3) << -1.0, 0.0, frame.cols, 0.0, 1.0, 0.0);
            warpAffine(frame, reflected, Mx, frame.size());

            double scale = 0.8;
            double rad = ui.anguloRotacion * CV_PI / 180.0;
            double alpha = scale * cos(rad);
            double beta = scale * sin(rad);
            double cx = frame.cols / 2.0;
            double cy = frame.rows / 2.0;
            Mat rotMat = (Mat_<double>(2, 3) << alpha, beta, (1.0 - alpha) * cx - beta * cy, -beta, alpha, beta * cx + (1.0 - alpha) * cy);
            warpAffine(frame, rotated, rotMat, frame.size());
            if (!ui.pausa) ui.anguloRotacion += 2.5;

            Mat shearMat = (Mat_<double>(2, 3) << 0.8, 0.25, 0.0, 0.0, 0.8, 0.0);
            warpAffine(frame, sheared, shearMat, frame.size());

            Mat origTag = frame.clone();
            putText(origTag, "1. Original", Point(12, 28), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 255), 2);
            putText(reflected, "2. Reflexion", Point(12, 28), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 255), 2);
            putText(rotated, "3. Rotacion", Point(12, 28), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 255), 2);
            putText(sheared, "4. Cizallamiento", Point(12, 28), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 255), 2);

            Mat top, bot;
            hconcat(origTag, reflected, top);
            hconcat(rotated, sheared, bot);
            vconcat(top, bot, vista);
            resize(vista, vista, frame.size());
            infoEstado = "Transformaciones Afines (Matrices 2x3 + warpAffine).";
        }
        else if (ui.modo == MODO_SCANNER) {
            Mat blurImg, edges, dilEdges;
            GaussianBlur(gray, blurImg, Size(5, 5), 0);
            Canny(blurImg, edges, 75, 200);
            dilate(edges, dilEdges, getStructuringElement(MORPH_RECT, Size(3, 3)));

            vector<vector<Point>> contornos;
            findContours(dilEdges, contornos, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

            vector<Point> docContorno;
            double maxArea = 0;
            for (size_t i = 0; i < contornos.size(); i++) {
                double area = contourArea(contornos[i]);
                if (area > 5000) {
                    double peri = arcLength(contornos[i], true);
                    vector<Point> approx;
                    approxPolyDP(contornos[i], approx, 0.02 * peri, true);
                    if (approx.size() == 4 && area > maxArea) {
                        maxArea = area;
                        docContorno = approx;
                    }
                }
            }

            Mat izquierda = frame.clone();
            Mat derecha(frame.rows, frame.cols / 2, CV_8UC3, Scalar(30, 34, 42));
            putText(derecha, "Sin documento (4 esquinas)", Point(20, frame.rows / 2), FONT_HERSHEY_SIMPLEX, 0.55, Scalar(180, 180, 180), 1);

            if (docContorno.size() == 4) {
                vector<Point> ord = ordenarPuntosDocumento(docContorno);
                for (int i = 0; i < 4; i++) {
                    line(izquierda, ord[i], ord[(i + 1) % 4], Scalar(0, 255, 0), 3);
                    circle(izquierda, ord[i], 7, Scalar(0, 0, 255), FILLED);
                }
                Point2f src[4] = { ord[0], ord[1], ord[2], ord[3] };
                Point2f dst[4] = { Point2f(0, 0), Point2f((float)derecha.cols, 0), Point2f(0, (float)derecha.rows), Point2f((float)derecha.cols, (float)derecha.rows) };
                Mat M = getPerspectiveTransform(src, dst);
                warpPerspective(frame, derecha, M, derecha.size());
            }

            resize(izquierda, izquierda, Size(frame.cols / 2, frame.rows));
            hconcat(izquierda, derecha, vista);
            infoEstado = "Document Scanner | Deteccion de cuadrilatero y rectificacion warpPerspective.";
        }
        else if (ui.modo == MODO_PLACAS) {
            Mat blurImg, edges;
            GaussianBlur(gray, blurImg, Size(5, 5), 0);
            Canny(blurImg, edges, 100, 200);

            vector<vector<Point>> contornos;
            findContours(edges, contornos, RETR_TREE, CHAIN_APPROX_SIMPLE);

            vista = frame.clone();
            Rect mejorCaja;
            int maxScore = 0;

            for (size_t i = 0; i < contornos.size(); i++) {
                Rect r = boundingRect(contornos[i]);
                if (r.height > 0) {
                    float prop = (float)r.width / (float)r.height;
                    int area = r.width * r.height;
                    if (prop > 2.0f && prop < 6.0f && area > 1200 && area < 60000) {
                        if (area > maxScore) {
                            maxScore = area;
                            mejorCaja = r;
                        }
                    }
                }
            }

            if (maxScore > 0) {
                rectangle(vista, mejorCaja, Scalar(0, 255, 0), 3);
                putText(vista, "Placa Candidata", Point(mejorCaja.x, max(22, mejorCaja.y - 8)),
                    FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 0), 2);

                Mat zoom = frame(mejorCaja).clone();
                resize(zoom, zoom, Size(220, 80));
                zoom.copyTo(vista(Rect(vista.cols - 235, 15, 220, 80)));
                rectangle(vista, Rect(vista.cols - 235, 15, 220, 80), Scalar(0, 255, 0), 2);
            }
            infoEstado = "Detector de Placas | Filtro geometrico por proporcion (2.0 < w/h < 6.0).";
        }
        else if (ui.modo == MODO_PAINTER) {
            vista = frame.clone();
            Mat hsv;
            cvtColor(vista, hsv, COLOR_BGR2HSV);

            for (size_t c = 0; c < rangosHSV.size(); c++) {
                Mat mask;
                inRange(hsv,
                    Scalar(rangosHSV[c][0], rangosHSV[c][1], rangosHSV[c][2]),
                    Scalar(rangosHSV[c][3], rangosHSV[c][4], rangosHSV[c][5]),
                    mask);

                erode(mask, mask, se, Point(-1, -1), 1);
                dilate(mask, mask, se, Point(-1, -1), 2);

                vector<vector<Point>> contornos;
                findContours(mask, contornos, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
                for (size_t i = 0; i < contornos.size(); i++) {
                    if (contourArea(contornos[i]) > 1200) {
                        Rect box = boundingRect(contornos[i]);
                        trazosPainter.push_back({ box.x + box.width / 2, box.y, (int)c });
                    }
                }
            }

            for (size_t i = 0; i < trazosPainter.size(); i++) {
                circle(vista, Point(trazosPainter[i][0], trazosPainter[i][1]), 9, coloresTrazo[trazosPainter[i][2]], FILLED);
            }
            infoEstado = "Virtual Painter (HSV + Morfologia) | Usa un objeto azul o verde.";
        }

        dibujarInterfaz(vista, ui, infoEstado);
        imshow(winName, vista);

        char key = (char)waitKey(15);
        if (key == 'q' || key == 27) break;
        if (key == 'c') ui.limpiarLienzo = true;
    }

    if (camaraDisponible) capCamara.release();
    if (capVideo.isOpened()) capVideo.release();
    destroyAllWindows();
    return 0;
}
