# Sistema de Visión Artificial e Interfaz Interactiva con OpenCV y C++

Aplicación de visión por computadora desarrollada en **C++** y **OpenCV** que integra los talleres prácticos y mini-proyectos del curso de Procesamiento de Imágenes dentro de una interfaz gráfica unificada en tiempo real (`UI_VisionArtificial.cpp`).

## Entorno de Desarrollo
* **Lenguaje:** C++
* **Biblioteca:** OpenCV 5.0 (`opencv_world500.lib`)
* **IDE y Configuración:** Visual Studio (Modo `Release`, arquitectura `x64`)

---

## Estrategia de Ramificación (Git)

El repositorio sigue un flujo de ramas organizado por módulos funcionales y etapas de desarrollo:
* `main`: Rama principal con la versión estable, compilada y lista para entrega final (incluye la UI unificada y documentación completa).
* `develop`: Rama de integración donde se unifican y prueban los talleres individuales antes de pasar a `main`.
* `feature/camara-calibracion`: Captura de video (`VideoCapture`), detección de esquinas en tablero de ajedrez (`findChessboardCorners`, `cornerSubPix`), calibración óptica (`calibrateCamera`) y corrección de distorsión (`undistort`).
* `feature/filtros-histogramas`: Filtros espaciales (caja, mediana, Sobel) y cálculo/ecualización de histogramas (`calcHist`, `equalizeHist`).
* `feature/morfologia-segmentacion`: Umbralización binaria y de Otsu, morfología matemática (erosión y dilatación), detección de contornos y caracterización geométrica (área, perímetro, centroide y *bounding box*).
* `feature/ui-interaccion`: Interfaz gráfica interactiva en ventana OpenCV con panel lateral de botones (`setMouseCallback`) y controles deslizantes (`createTrackbar`).

---

## Arquitectura del Sistema

El proyecto utiliza una **arquitectura modular orientada a flujo de procesamiento (*pipeline*)**, separando los talleres individuales de la interfaz interactiva unificada:

```text
Vision-Artificial-main/
├── README.md                              # Documentación, estrategia de ramas y arquitectura
├── UI_VisionArtificial.cpp                # Punto de entrada principal: UI gráfica con botones y sliders
├── Funcionamiento Camara Taller 1.cpp     # Taller 1: Inicialización y captura de video en vivo
├── Ajedrez Taller2.cpp                    # Taller 2: Detección de esquinas de tablero y calibración
├── Cuatro Filtros Taller 3.cpp            # Taller 3: Convolución espacial (Caja, Mediana, Sobel)
├── Transformaciones afines Taller 4.cpp   # Taller 4: Reflexión, rotación y cizallamiento (warpAffine)
├── Virtual Painter.cpp                    # Aplicación: Segmentación HSV, morfología y dibujo en vivo
├── Document Scanner.cpp                   # Aplicación: Detección de contornos y perspectiva (warpPerspective)
├── Plate detector.cpp                     # Aplicación: Localización geométrica y recorte de placas
└── proyecto1..4.jpg                       # Evidencias gráficas de los talleres
