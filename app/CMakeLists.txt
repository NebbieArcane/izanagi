set(IZANAGI_RESOURCES
  ${CMAKE_SOURCE_DIR}/resources/izanagi.qrc
)

add_executable(izanagi
  main.cpp
  main_window.cpp
  workspace_manager.cpp
  area_panel.cpp
  exit_dialog.cpp
  exit_dialog.hpp
  project_store.cpp
  project_store.hpp
  project_panel.cpp
  project_panel.hpp
  workspace_tree.cpp
  workspace_tree.hpp
  area_panel.hpp
  workspace_manager.hpp
  main_window.hpp
  app_theme.cpp
  app_theme.hpp
  app_i18n.cpp
  app_i18n.hpp
  edit_menu.cpp
  edit_menu.hpp
  spin_box_wheel_guard.cpp
  spin_box_wheel_guard.hpp
  file_dialogs.cpp
  file_dialogs.hpp
  flag_editor.cpp
  flag_editor.hpp
  line_limited_edit.cpp
  line_limited_edit.hpp
  mud_color_common.cpp
  mud_color_common.hpp
  mud_color_widgets.cpp
  mud_color_widgets.hpp
  mud_color_dialogs.cpp
  mud_color_dialogs.hpp
  mud_color_list_delegate.cpp
  mud_color_list_delegate.hpp
  release_update_util.cpp
  release_update_util.hpp
  release_update_checker.cpp
  release_update_checker.hpp
  validation_report_ui.cpp
  validation_report_ui.hpp
  extra_desc_editor.cpp
  extra_desc_editor.hpp
  editors.cpp
  editors.hpp
  special_proc_catalog_dialog.cpp
  special_proc_catalog_dialog.hpp
  ${IZANAGI_RESOURCES}
)

target_include_directories(izanagi
  PRIVATE
    ${CMAKE_BINARY_DIR}/generated
)

target_link_libraries(izanagi
  PRIVATE
    eleutheria_core
    Qt6::Widgets
    Qt6::Gui
    Qt6::Core
    Qt6::Network
)

target_compile_features(izanagi PRIVATE cxx_std_17)

if(WIN32)
  set_target_properties(izanagi PROPERTIES WIN32_EXECUTABLE TRUE)
elseif(APPLE)
  set(IZANAGI_MAC_ICON "${CMAKE_SOURCE_DIR}/resources/icons/izanagi-1024.png")
  set_target_properties(izanagi PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/macos/Info.plist.in"
    MACOSX_BUNDLE_BUNDLE_NAME "Izanagi"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.nebbiearcane.izanagi"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
  )
  add_custom_command(TARGET izanagi POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_BUNDLE_DIR:izanagi>/Contents/Resources"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${IZANAGI_MAC_ICON}"
            "$<TARGET_BUNDLE_DIR:izanagi>/Contents/Resources/izanagi.png"
    COMMENT "Copia icona Izanagi nel bundle macOS"
  )
endif()

set_target_properties(izanagi PROPERTIES OUTPUT_NAME "izanagi")
