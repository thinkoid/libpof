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

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            Button {
                text: "Open…"
                onClicked: openDialog.open()
            }
            Label {
                Layout.fillWidth: true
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
