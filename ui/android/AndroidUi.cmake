if(VEXA_TABLET_UI)
    target_compile_definitions(Vexa PRIVATE VEXA_NATIVE_FORCE_TABLET)
endif()
target_sources(Vexa PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/AndroidUi.h
    ${CMAKE_CURRENT_LIST_DIR}/AndroidUi.cpp
)
set(vexa_android_package "${CMAKE_CURRENT_BINARY_DIR}/vexa-android-package")
file(MAKE_DIRECTORY "${vexa_android_package}")
file(COPY "${vexa_icon_dir}/android/" DESTINATION "${vexa_android_package}")
# Rebuild only our generated Java namespace. Copying a directory on top of an
# older package leaves removed classes behind (NativeUi, NativeEdit, NativeScroll).
set(vexa_android_java_package "${vexa_android_package}/src/com/vexa/mobile")
file(REMOVE_RECURSE "${vexa_android_java_package}")
file(MAKE_DIRECTORY "${vexa_android_java_package}")
set(vexa_android_java_names
    NativeAccountDialog.java
    NativeDepositFields.java
    NativeApp.java
    NativeCalendar.java
    NativeCategoryDialog.java
    NativeCryptoAccountDialog.java
    NativeChart.java
    NativeForms.java
    NativeList.java
    NativeOperationDialog.java
    NativeRuler.java
    NativeScreens.java
    NativeTheme.java
    VexaActivity.java
)
foreach(vexa_java_name IN LISTS vexa_android_java_names)
    configure_file(
        "${CMAKE_CURRENT_LIST_DIR}/src/com/vexa/mobile/${vexa_java_name}"
        "${vexa_android_java_package}/${vexa_java_name}"
        COPYONLY
    )
endforeach()
file(MAKE_DIRECTORY "${vexa_android_package}/assets/vexa/fonts")
file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/editorial/" DESTINATION "${vexa_android_package}/assets/vexa/fonts")
get_filename_component(vexa_qt_root "${Qt6Core_DIR}/../../.." ABSOLUTE)
file(READ "${vexa_qt_root}/src/android/templates/build.gradle" vexa_gradle)
string(APPEND vexa_gradle "\nandroid { compileOptions { sourceCompatibility JavaVersion.VERSION_17; targetCompatibility JavaVersion.VERSION_17 } }\ndependencies { implementation 'androidx.recyclerview:recyclerview:1.4.0'; implementation 'androidx.core:core:1.17.0' }\n")
file(WRITE "${vexa_android_package}/build.gradle" "${vexa_gradle}")
file(WRITE "${vexa_android_package}/gradle.properties" "android.useAndroidX=true\norg.gradle.jvmargs=-Xmx2048m -Dfile.encoding=UTF-8\n")
file(READ "${vexa_qt_root}/src/android/templates/AndroidManifest.xml" vexa_manifest)
string(REPLACE "org.qtproject.qt.android.bindings.QtActivity" "com.vexa.mobile.VexaActivity" vexa_manifest "${vexa_manifest}")
file(WRITE "${vexa_android_package}/AndroidManifest.xml" "${vexa_manifest}")
set_target_properties(Vexa PROPERTIES QT_ANDROID_PACKAGE_SOURCE_DIR "${vexa_android_package}")
