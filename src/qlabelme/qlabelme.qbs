import qbs
import qbs.Xml
import qbs.File
import qbs.FileInfo
import QbsUtl

 Product {
    name: "QLabelMe"
    targetName: "qlabelme"
    condition: true

    type: ["application"]
    destinationDirectory: "./bin"

    Depends { name: "cpp" }
    Depends { name: "PProto" }
    Depends { name: "QGraphics" }
    //Depends { name: "QUtils" }
    Depends { name: "RapidJson" }
    Depends { name: "SharedLib" }
    Depends { name: "Yaml" }
    Depends { name: "Qt"; submodules: ["core", "network", "widgets"] }

    cpp.defines: project.cppDefines
    cpp.cxxFlags: project.cxxFlags
    cpp.cxxLanguageVersion: project.cxxLanguageVersion

    Properties {
        condition: qbs.targetOS.contains("windows")
        cpp.driverLinkerFlags: ["--machine-windows"]
        cpp.libraryPaths: ["C:/opt/libs/tiff-mingw810/lib"]
    }

    cpp.includePaths: [
        "./",
        "./widgets",
        "./undo"
    ].concat(qbs.targetOS.contains("windows")
        ? ["C:/opt/libs/tiff-mingw810/include"]
        : [])

    Group {
        name: "resources"
        files: [
            "qlabelme.qrc",
            "qlabelme.rc",
        ]
    }

    Group {
        name: "widgets"
        prefix: "widgets/"
        files: [
            "about_program.cpp",
            "about_program.h",
            "about_program.ui",
            "document.cpp",
            "document.h",
            "graphics_view.cpp",
            "graphics_view.h",
            "license.cpp",
            "license.h",
            "license.ui",
            "load_geometry.cpp",
            "load_geometry.h",
            "main_window.cpp",
            "main_window.h",
            "main_window.ui",
            "message_box.cpp",
            "message_box.h",
            "project_settings.cpp",
            "project_settings.h",
            "project_settings.ui",
            "restoreautosave.cpp",
            "restoreautosave.h",
            "restoreautosave.ui",
            "select_class.cpp",
            "select_class.h",
            "select_class.ui",
            "settings.cpp",
            "settings.h",
            "settings.ui",
            "unsaved_changes.cpp",
            "unsaved_changes.h",
            "unsaved_changes.ui",
            "user_guide.cpp",
            "user_guide.h",
            "user_guide.md",
            "user_guide.ui",
        ]
    }
    Group {
        name: "undo"
        prefix: "undo/"
        files: [
            "undo_stack.cpp",
            "undo_stack.h",
        ]
    }
    Group {
        name: "translations"
        prefix: "../../translations/"
        files: [
            "qlabelme_en.ts",
            "qlabelme_ru.ts"
        ]
    }
    // // Сгенерированные .qm подаем на вход механизму ресурсов
    // Group {
    //     fileTagsFilter: ["qm"]
    //     fileTags: ["qt.core.resource_data"]
    // }

    // // Настройки ресурса
    // Qt.core.resourceSourceBase: Qt.core.qmDir
    // Qt.core.resourcePrefix: "/translations"
    // Qt.core.resourceFileBaseName: "translations"
    // Формируем ресурс из переводов, созданных lrelease.
    Rule {
        multiplex: true
        inputs: ["qm"]

        Artifact {
            filePath: "translations.qrc"
            fileTags: ["qrc"]
        }

        prepare: {
            var cmd = new JavaScriptCommand();
            cmd.description = "generating translation resources";
            cmd.sourceCode = function() {
                var doc = new Xml.DomDocument("RCC");

                var root = doc.createElement("RCC");
                doc.appendChild(root);

                var resource = doc.createElement("qresource");
                resource.setAttribute("prefix", "/translations");
                root.appendChild(resource);

                var translations = inputs["qm"];

                for (var i = 0; i < translations.length; ++i) {
                    var translation = translations[i];
                    var file = doc.createElement("file");
                    file.setAttribute("alias", translation.fileName);
                    file.appendChild(
                        doc.createTextNode(translation.filePath));
                    resource.appendChild(file);
                }

                doc.save(output.filePath, 4);
            };
            return [cmd];
        }
    }

    cpp.dynamicLibraries: [
        "pthread",
        "tiff"
    ]

    files: [
        "qlabelme.cpp",
    ]
}
