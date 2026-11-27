#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>

using namespace cv;
using namespace std;

bool calibrarYCorregir(VideoCapture& cap, Size boardSize = Size(7, 5), float squareSize = 25.0f, int numMuestras = 15) {
    vector<vector<Point3f>> objectPoints;
    vector<vector<Point2f>> imagePoints;

    vector<Point3f> objp;
    for (int i = 0; i < boardSize.height; i++) {
        for (int j = 0; j < boardSize.width; j++) {
            objp.push_back(Point3f(j * squareSize, i * squareSize, 0.0f));
        }
    }

    Mat frame, gray, undistorted;
    Size imageSize;
    int capturadas = 0;

    cout << "Muestra el tablero y presiona 'c' para capturar (" << numMuestras << " muestras). 'q' para salir." << endl;

    while (capturadas < numMuestras) {
        cap >> frame;
        if (frame.empty()) break;
        imageSize = frame.size();
        cvtColor(frame, gray, COLOR_BGR2GRAY);

        vector<Point2f> corners;
        bool found = findChessboardCorners(gray, boardSize, corners,
            CALIB_CB_ADAPTIVE_THRESH + CALIB_CB_NORMALIZE_IMAGE);

        Mat vis = frame.clone();
        if (found) {
            cornerSubPix(gray, corners, Size(11, 11), Size(-1, -1),
                TermCriteria(TermCriteria::EPS + TermCriteria::MAX_ITER, 30, 0.1));
            drawChessboardCorners(vis, boardSize, corners, found);
        }

        imshow("Captura Calibracion", vis);
        char key = (char)waitKey(10);
        if (key == 'q') return false;
        if (key == 'c' && found) {
            imagePoints.push_back(corners);
            objectPoints.push_back(objp);
            capturadas++;
            cout << "Muestra " << capturadas << "/" << numMuestras << " guardada." << endl;
        }
    }

    if (capturadas < 5) {
        cout << "Insuficientes muestras para calibrar." << endl;
        return false;
    }

    Mat cameraMatrix, distCoeffs;
    vector<Mat> rvecs, tvecs;
    double rms = calibrateCamera(objectPoints, imagePoints, imageSize, cameraMatrix, distCoeffs, rvecs, tvecs);
    cout << "Error RMS de calibracion: " << rms << endl;
    cout << "Matriz intrinseca:\n" << cameraMatrix << endl;
    cout << "Coeficientes de distorsion:\n" << distCoeffs << endl;

    while (true) {
        cap >> frame;
        if (frame.empty()) break;
        undistort(frame, undistorted, cameraMatrix, distCoeffs);
        imshow("Original", frame);
        imshow("Imagen Corregida (Undistort)", undistorted);
        if (waitKey(15) == 'q') break;
    }
    return true;
}
