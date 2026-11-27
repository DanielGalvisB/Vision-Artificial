# Sistema de Vision Artificial en C++ con OpenCV

Proyecto integrador de talleres y aplicaciones de Visión por Computadora desarrollados en **C++** y **OpenCV**, orientado a la captura de video, calibración de cámara, filtrado espacial, análisis de histogramas, binarización, morfología matemática, segmentación y caracterización de objetos.

## Entorno de Desarrollo
* **Lenguaje:** C++
* **Biblioteca:** OpenCV (`opencv_world500.lib`)
* **IDE / Plataforma:** Visual Studio (Modo Release, arquitectura x64)

## Ramificación (Git)
* `main`: Rama principal con la versión estable y consolidada para entrega.
* `develop`: Rama de integración de talleres y módulos en desarrollo.
* `feature/camara-calibracion`: Captura de video, detección de tablero de ajedrez y calibración óptica.
* `feature/filtros-histogramas`: Filtros espaciales (caja, mediana, Sobel, Canny) y cálculo/visualización de histogramas.
* `feature/morfologia-segmentacion`: Binarización, erosión y dilatación morfológica, segmentación y caracterización geométrica.
* `feature/ui-interaccion`: Menú interactivo y controles dinámicos (`trackbars`) para probar los módulos.

## Arquitectura del Sistema
El proyecto se organiza bajo un enfoque **modular por etapas del pipeline de visión artificial**:

```text
Vision-Artificial-main/
├── README.md                          # Documentación general, ramas y arquitectura
├── Funcionamiento Camara Taller 1.cpp # Adquisición de video en tiempo real (VideoCapture)
├── Ajedrez Taller2.cpp                # Detección de esquinas de tablero y calibración de cámara
├── Cuatro Filtros Taller 3.cpp        # Filtros espaciales (Original, Caja, Mediana, Sobel)
├── Transformaciones afines Taller 4.cpp # Transformaciones afines (reflexión, rotación, cizallamiento)
├── Virtual Painter.cpp                # Segmentación HSV, seguimiento y trazado en vivo
├── Document Scanner.cpp               # Detección de contornos y rectificación de perspectiva
├── Plate detector.cpp                 # Filtrado, detección de contornos rectangulares y recorte
└── proyecto1..4.jpg                   # Evidencias gráficas de ejecución

