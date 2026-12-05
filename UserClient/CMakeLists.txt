cmake_minimum_required(VERSION 3.19)
project(UserClient LANGUAGES CXX)
set(CMAKE_AUTORCC ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Sql Network Multimedia MultimediaWidgets TextToSpeech)

qt_standard_project_setup()

qt_add_executable(UserClient
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    connection.h connection.cpp connection.ui
    resources.qrc
)

target_link_libraries(UserClient
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt6::Sql
        Qt6::Network
        Qt6::Multimedia
        Qt6::MultimediaWidgets
        Qt6::TextToSpeech
)

# 第三方库根目录：CMake 中路径建议用正斜杠 /，避免 \ 被当作转义符
set(SEETA_ROOT  "C:/hlp_code/8.QT-pro/FaceRecognition/models/SeetaFace")
set(OpenCV_ROOT "C:/hlp_code/8.QT-pro/FaceRecognition/models/opencv")

# ---------- 对应 INCLUDEPATH ----------
target_include_directories(UserClient PRIVATE
    ${SEETA_ROOT}/include
    ${SEETA_ROOT}/include/seeta
    ${OpenCV_ROOT}/include
    ${OpenCV_ROOT}/include/opencv2
)

# ---------- 对应 LIBS += ... 通配符 ----------
# MinGW 下这些库是 .a 文件；MSVC 如果是 .lib，把 *.a 改成 *.lib
file(GLOB OPENCV_LIBS "${OpenCV_ROOT}/x64/mingw/lib/libopencv*.a")
file(GLOB SEETA_LIBS  "${SEETA_ROOT}/lib/libSeeta*.a")

target_link_libraries(UserClient PRIVATE
    ${OPENCV_LIBS}
    ${SEETA_LIBS}
)


install(TARGETS UserClient
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET UserClient
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
