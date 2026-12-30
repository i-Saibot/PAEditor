cmake_minimum_required(VERSION 3.21)

project(PAEditor VERSION 1.6.0 LANGUAGES CXX)
set(APP_ORGANIZATION "Saibot")

if (NOT WIN32)
	message(FATAL_ERROR "PAEditor supports Windows only")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets OpenGL OpenGLWidgets Network)
find_package(gtaformats CONFIG REQUIRED PATHS ${CMAKE_CURRENT_SOURCE_DIR}/third_party/gtaformats NO_DEFAULT_PATH)

qt_standard_project_setup()

qt_add_executable(PAEditor WIN32

	app.rc

#include

	include/ui/style.h
	include/ui/icons.h
	include/ui/sidebar.h
	include/ui/animationpanel.h
	include/ui/skinselector.h
	include/ui/lineedit.h
	include/ui/splash.h

	include/ui/modelgrid/modelgridconstants.h
	include/ui/modelgrid/modelgrid.h
	include/ui/modelgrid/modelgridmodel.h
	include/ui/modelgrid/modelgriddelegate.h

	include/ui/viewport/viewport.h
	include/ui/viewport/viewportpainter.h
	include/ui/viewport/gizmobar.h
	include/ui/viewport/flylook.h
	include/ui/cameramenu.h
	include/ui/colorwidgets.h

	include/ui/dialogs/dialog.h
	include/ui/dialogs/dialogutils.h
	include/ui/dialogs/projectdialog.h
	include/ui/dialogs/objectsdialog.h
	include/ui/dialogs/skinsdialog.h
	include/ui/dialogs/animationsdialog.h
	include/ui/dialogs/symmetrydialog.h
	include/ui/dialogs/manualinputdialog.h
	include/ui/dialogs/updatedialog.h

	include/ui/dialogs/colors/colorsdialog.h
	include/ui/dialogs/colors/colorpickerdialog.h

	include/ui/leftpanel/attachlist.h
	include/ui/leftpanel/attachtree.h

	include/ui/rightpanel/propertiespanel.h
	include/ui/rightpanel/panelwidgets.h
	include/ui/rightpanel/valuefield.h

	include/ui/topbar/topbar.h
	include/ui/topbar/topbarwidgets.h
	include/ui/topbar/updatebutton.h
	include/ui/topbar/undoredogroup.h
	include/ui/topbar/languagebutton.h

	include/constants.h
	include/languages.h
	include/mainwindow.h
	include/crashhandler.h
	include/updater.h

	include/viewport/viewportcamera.h
	include/viewport/posecontroller.h
	include/viewport/scenerenderer.h
	include/viewport/gizmo.h

	include/storage/jsonfile.h
	include/storage/paestorage.h

	include/attach/attacheditor.h
	include/attach/attachments.h
	include/attach/sampdata.h

	include/previews/previews.h
	include/previews/previewworker.h
	include/previews/previewscene.h
	include/previews/previewglrenderer.h

#src

	src/main.cpp

	src/ui/icons.cpp
	src/ui/sidebar.cpp
	src/ui/animationpanel.cpp
	src/ui/skinselector.cpp
	src/ui/splash.cpp
	src/ui/colorwidgets.cpp

	src/ui/modelgrid/modelgrid.cpp
	src/ui/modelgrid/modelgridmodel.cpp
	src/ui/modelgrid/modelgriddelegate.cpp

	src/ui/viewport/viewport.cpp
	src/ui/viewport/viewportpainter.cpp
	src/ui/viewport/gizmobar.cpp
	src/ui/viewport/flylook.cpp

	src/ui/cameramenu.cpp

	src/ui/dialogs/dialog.cpp
	src/ui/dialogs/dialogutils.cpp
	src/ui/dialogs/projectdialog.cpp
	src/ui/dialogs/objectsdialog.cpp
	src/ui/dialogs/skinsdialog.cpp
	src/ui/dialogs/animationsdialog.cpp
	src/ui/dialogs/symmetrydialog.cpp
	src/ui/dialogs/manualinputdialog.cpp
	src/ui/dialogs/updatedialog.cpp

	src/ui/dialogs/colors/colorsdialog.cpp
	src/ui/dialogs/colors/colorpickerdialog.cpp

	src/ui/leftpanel/attachlist.cpp
	src/ui/leftpanel/attachtree.cpp

	src/ui/rightpanel/propertiespanel.cpp
	src/ui/rightpanel/panelwidgets.cpp
	src/ui/rightpanel/valuefield.cpp

	src/ui/topbar/topbar.cpp
	src/ui/topbar/topbarwidgets.cpp
	src/ui/topbar/updatebutton.cpp
	src/ui/topbar/undoredogroup.cpp
	src/ui/topbar/languagebutton.cpp

	src/languages.cpp
	src/crashhandler.cpp
	src/updater.cpp

	src/mainwindow/mainwindow.cpp
	src/mainwindow/mainwindow_connections.cpp
	src/mainwindow/mainwindow_actions.cpp

	src/viewport/viewportcamera.cpp
	src/viewport/posecontroller.cpp
	src/viewport/scenerenderer.cpp
	src/viewport/gizmo.cpp

	src/storage/jsonfile.cpp
	src/storage/paeexport.cpp
	src/storage/paeresources.cpp
	src/storage/paestorage.cpp

	src/attach/attacheditor.cpp
	src/attach/attachments.cpp
	src/attach/sampdata.cpp

	src/previews/previews.cpp
	src/previews/previewworker.cpp
	src/previews/previewscene.cpp
	src/previews/previewglrenderer.cpp
)

qt_add_resources(PAEditor "styles" PREFIX "/styles" BASE styles FILES
	styles/base.qss
	styles/dialog.qss
	styles/attachlist.qss
	styles/propertiespanel.qss
	styles/topbar.qss
	styles/skinselector.qss
	styles/sidebar.qss
	styles/dialogproject.qss
	styles/gizmo.qss
)
qt_add_resources(PAEditor "shaders" PREFIX "/shaders" BASE shaders FILES
		shaders/preview.vert
		shaders/preview.frag
		shaders/scene.vert
		shaders/scene.frag
		shaders/floor.vert
		shaders/floor.frag
)

if (PROJECT_VERSION_TWEAK STREQUAL "")
	set(APP_VERSION_TWEAK 0)
else()
	set(APP_VERSION_TWEAK ${PROJECT_VERSION_TWEAK})
endif()

configure_file(version.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/version.h @ONLY)
set_source_files_properties(app.rc PROPERTIES OBJECT_DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/generated/version.h)

target_compile_definitions(PAEditor PRIVATE PAE_VERSION="${PROJECT_VERSION}" NOMINMAX)

target_include_directories(PAEditor PRIVATE
	${CMAKE_CURRENT_BINARY_DIR}/generated
	${CMAKE_CURRENT_SOURCE_DIR}/include
	${CMAKE_CURRENT_SOURCE_DIR}/include/previews
	${CMAKE_CURRENT_SOURCE_DIR}/third_party/gtaformats/include
)
target_link_libraries(PAEditor PRIVATE
	Qt6::Core
	Qt6::Gui
	Qt6::Widgets
	Qt6::OpenGL
	Qt6::OpenGLWidgets
	Qt6::Network
	gtaformats::gtaformats
	dwmapi
)

add_custom_target(PAEditorLanguages ALL COMMAND ${CMAKE_COMMAND} -E copy_directory
		${CMAKE_CURRENT_SOURCE_DIR}/languages
		$<TARGET_FILE_DIR:PAEditor>/data/languages
	VERBATIM
)
add_dependencies(PAEditor PAEditorLanguages)

if (MINGW)
	target_compile_options(PAEditor PRIVATE -g)
	add_custom_command(TARGET PAEditor POST_BUILD
		COMMAND ${CMAKE_OBJCOPY} --only-keep-debug $<TARGET_FILE:PAEditor> $<TARGET_FILE_DIR:PAEditor>/PAEditor.debug
		COMMAND ${CMAKE_OBJCOPY} --strip-debug $<TARGET_FILE:PAEditor>
		VERBATIM
	)
endif()