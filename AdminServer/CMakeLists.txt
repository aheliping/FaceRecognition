cmake_minimum_required(VERSION 3.19)
project(AdminServer LANGUAGES CXX)
set(CMAKE_AUTORCC ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Sql Network)

qt_standard_project_setup()

qt_add_executable(AdminServer
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    settings.h settings.cpp settings.ui
    login.h login.cpp login.ui
    editinfo.h editinfo.cpp editinfo.ui
    delinfo.h delinfo.cpp delinfo.ui
    editpro.h editpro.cpp editpro.ui
    resources.qrc
)

target_link_libraries(AdminServer
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt6::Sql
        Qt6::Network
)

# 第三方库根目录：CMake 中路径建议用正斜杠 /，避免 \ 被当作转义符
set(SEETA_ROOT  "C:/SeetaFace")
set(OpenCV_ROOT "C:/opencv452")

# ---------- 对应 INCLUDEPATH ----------
target_include_directories(AdminServer PRIVATE
    ${SEETA_ROOT}/include
    ${SEETA_ROOT}/include/seeta
    ${OpenCV_ROOT}/include
    ${OpenCV_ROOT}/include/opencv2
)

# ---------- 对应 LIBS += ... 通配符 ----------
# MinGW 下这些库是 .a 文件；MSVC 如果是 .lib，把 *.a 改成 *.lib
file(GLOB OPENCV_LIBS "${OpenCV_ROOT}/x64/mingw/lib/libopencv*.a")
file(GLOB SEETA_LIBS  "${SEETA_ROOT}/lib/libSeeta*.a")

target_link_libraries(AdminServer PRIVATE
    ${OPENCV_LIBS}
    ${SEETA_LIBS}
)

install(TARGETS AdminServer
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET AdminServer
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
