import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtQuick3D
import QtQuick3D.Helpers

ApplicationWindow {
    id: win
    visible: true
    width: 1100
    height: 760
    title: "pofview — " + doc.status

    // Comfortable control sizing on HiDPI displays; children inherit this.
    // Material style + Dark theme/accent come from qtquickcontrols2.conf.
    font.pointSize: 14

    // "surface" | "wireframe" (| "textured" -- not yet)
    property string renderMode: "surface"

    Shortcut {
        sequence: "Escape"
        onActivated: Qt.quit()
    }

    // Toolbar buttons, sized up for HiDPI.
    component PadButton: Button {
        leftPadding: 24
        rightPadding: 24
        topPadding: 12
        bottomPadding: 12
    }

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            spacing: 10
            PadButton {
                text: "Open…"
                onClicked: openDialog.open()
            }
            ToolSeparator {}
            PadButton {
                text: "Surface"
                checkable: true
                checked: win.renderMode === "surface"
                onClicked: win.renderMode = "surface"
            }
            PadButton {
                text: "Wireframe"
                checkable: true
                checked: win.renderMode === "wireframe"
                onClicked: win.renderMode = "wireframe"
            }
            Item {
                Layout.fillWidth: true
            }
            Label {
                text: doc.status
                elide: Text.ElideRight
            }
        }
    }

    View3D {
        id: view
        anchors.fill: parent

        environment: SceneEnvironment {
            backgroundMode: SceneEnvironment.Color
            clearColor: "#1e1f22"
            antialiasingMode: SceneEnvironment.MSAA
            antialiasingQuality: SceneEnvironment.High
            debugSettings: DebugSettings {
                wireframeEnabled: win.renderMode === "wireframe"
            }
        }

        Node {
            id: origin
        }

        PerspectiveCamera {
            id: camera
            z: doc.radius * 3
            clipNear: Math.max(1.0, doc.radius * 0.01)
            clipFar: doc.radius * 20
        }

        DirectionalLight {
            eulerRotation: Qt.vector3d(-30, -70, 0)
        }
        DirectionalLight {
            eulerRotation: Qt.vector3d(-140, 100, 0)
            brightness: 0.5
        }

        Model {
            id: ship
            geometry: doc.geometry
            materials: PrincipledMaterial {
                baseColor: "#b9bec7"
                roughness: 0.55
                cullMode: Material.NoCulling
            }
        }

        OrbitCameraController {
            origin: origin
            camera: camera
        }
    }

    FileDialog {
        id: openDialog
        title: "Open POF model"
        nameFilters: ["POF / PMF models (*.pof *.pmf)", "All files (*)"]
        onAccepted: doc.load(selectedFile)
    }
}
