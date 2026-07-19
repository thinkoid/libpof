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

    // "surface" | "wireframe" | "textured"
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
            PadButton {
                text: "Textured"
                checkable: true
                checked: win.renderMode === "textured"
                onClicked: win.renderMode = "textured"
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

        // The camera must be a child of the pivot node for OrbitCameraController
        // to swing it around the model on mouse drag.
        Node {
            id: origin
            PerspectiveCamera {
                id: camera
                z: doc.radius * 3
                clipNear: Math.max(1.0, doc.radius * 0.05)
                clipFar: doc.radius * 40
            }
        }

        // Key light: upper-left-front.
        DirectionalLight {
            eulerRotation: Qt.vector3d(-35, -60, 0)
            brightness: 1.0
        }
        // Fill from the opposite side so shadowed faces don't go pure black.
        DirectionalLight {
            eulerRotation: Qt.vector3d(15, 120, 0)
            brightness: 0.5
        }
        // Soft under-fill -- stands in for ambient (Quick3D has no ambient node;
        // real ambient would be an IBL light probe).
        DirectionalLight {
            eulerRotation: Qt.vector3d(80, 0, 0)
            brightness: 0.25
        }
        // Point light above and to the left, scaled to the model size, with no
        // distance falloff so it reads the same on large and small models.
        PointLight {
            position: Qt.vector3d(-doc.radius * 1.5, doc.radius * 2.0,
                                  doc.radius * 1.2)
            brightness: 0.8
            constantFade: 1.0
            linearFade: 0.0
            quadraticFade: 0.0
        }

        // One Model per texture group. Surface/wireframe show flat grey;
        // textured mode maps each group's decoded bitmap (fed in from C++ as
        // TextureData). Wireframe is a global SceneEnvironment overlay.
        Repeater3D {
            model: doc.groupCount
            delegate: Model {
                required property int index
                readonly property var texData: doc.groupTextureData(index)
                readonly property bool showTex: win.renderMode === "textured"
                                                && texData !== null
                geometry: doc.groupGeometry(index)
                materials: PrincipledMaterial {
                    cullMode: Material.NoCulling
                    roughness: 0.6
                    baseColor: showTex ? "#ffffff" : "#b9bec7"
                    baseColorMap: showTex ? tex : null
                }
                Texture {
                    id: tex
                    textureData: texData
                }
            }
        }

        OrbitCameraController {
            anchors.fill: parent
            origin: origin
            camera: camera
            automaticClipping: false
        }
    }

    FileDialog {
        id: openDialog
        title: "Open POF model"
        nameFilters: ["POF / PMF models (*.pof *.pmf)", "All files (*)"]
        onAccepted: doc.load(selectedFile)
    }
}
