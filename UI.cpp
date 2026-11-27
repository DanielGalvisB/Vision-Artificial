#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>

using namespace cv;
using namespace std;

enum ModoApp {
    MODO_CAMARA_CALIB = 0,
    MODO_FILTROS = 1,
    MODO_HISTOGRAMA = 2,
    MODO_BIN_MORF = 3,
    MODO_SEG_CARAC = 4,
    MODO_PLACAS = 5,
    MODO_PAINTER = 6
};

struct EstadoUI {
    int modo = MODO_CAMARA_CALIB;
    int umbral = 120;
    int kernel = 5;
    int iterErosion = 1;
    int iterDilatacion = 1;
    int areaMinima = 800;
    bool pausa = false;
    bool modoCalibrado = false;
    bool capturarMuestra = false;
    bool calcularCalib = false;
    bool limpiarLienzo = false;

    vector<Rect> botonesModos;
    vector<Rect> botonesAccion;

    vector<string> nombresModos = {
        "1. Camara/Calib",
        "2. Filtros",
        "3. Histograma",
        "4. Bin + Morf",
        "5. Seg + Carac",
        "6. Placas",
        "7. Painter"
    };
};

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
            if (i == 0) ui->pausa = !ui->pausa;
            else if (i == 1) ui->capturarMuestra = true;
            else if (i == 2) ui->calcularCalib = true;
            else if (i == 3) ui->limpiarLienzo = true;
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

    putText(canvas, "Histograma Original", Point(
