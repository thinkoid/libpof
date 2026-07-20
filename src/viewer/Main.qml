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

    // "surface" | "wireframe" | "textured"
    property string renderMode: "surface"

    // HUD accent, worn by the active render mode.
    readonly property color accent: "#2ec4b6"
    // HUD button label size and family (fontconfig resolves "monospace").
    readonly property int hudFontSize: 17
    readonly property string hudFontFamily: "Iosevka"

    Shortcut {
        sequence: "Escape"
        onActivated: Qt.quit()
    }

    // A flat HUD button: just the label, with a snug highlight hugging the
    // name -- accent fill when active, a faint wash on hover. No box, no border.
    component HudButton: Rectangle {
        id: btn
        property string label
        property bool active: false
        signal clicked

        implicitWidth: btnText.implicitWidth + 12
        implicitHeight: btnText.implicitHeight + 4
        radius: 4
        color: active ? win.accent
             : hover.hovered ? Qt.rgba(1, 1, 1, 0.14)
             : "transparent"

        Text {
            id: btnText
            anchors.centerIn: parent
            text: btn.label
            font.family: win.hudFontFamily
            font.pointSize: win.hudFontSize
            color: btn.active ? "#0a0e10" : "#e7ebf0"
        }
        HoverHandler { id: hover }
        TapHandler { onTapped: btn.clicked() }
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

    // Floating HUD: translucent controls over the scene, brightening to full
    // opacity while the pointer is over them and dimming back when it leaves.
    Rectangle {
        id: hud
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 16
        radius: 10
        color: Qt.rgba(0, 0, 0, 0.55)
        implicitWidth: hudRow.implicitWidth + 20
        implicitHeight: hudRow.implicitHeight + 8

        opacity: hudHover.hovered ? 1.0 : 0.4
        Behavior on opacity {
            NumberAnimation { duration: 160; easing.type: Easing.OutCubic }
        }
        HoverHandler { id: hudHover }

        RowLayout {
            id: hudRow
            anchors.centerIn: parent
            spacing: 4

            HudButton {
                label: "Open..."
                onClicked: openDialog.open()
            }
            // Divider: sets Open… apart from the render-mode group.
            Rectangle {
                Layout.leftMargin: 6
                Layout.rightMargin: 6
                Layout.preferredWidth: 1
                Layout.fillHeight: true
                Layout.topMargin: 2
                Layout.bottomMargin: 2
                color: Qt.rgba(1, 1, 1, 0.22)
            }
            HudButton {
                label: "Surface"
                active: win.renderMode === "surface"
                onClicked: win.renderMode = "surface"
            }
            HudButton {
                label: "Wireframe"
                active: win.renderMode === "wireframe"
                onClicked: win.renderMode = "wireframe"
            }
            HudButton {
                label: "Textured"
                active: win.renderMode === "textured"
                onClicked: win.renderMode = "textured"
            }
            Text {
                text: doc.status
                color: "#aab2bb"
                font.family: win.hudFontFamily
                font.pointSize: 12
                elide: Text.ElideRight
                verticalAlignment: Text.AlignVCenter
                Layout.maximumWidth: 240
                Layout.leftMargin: 8
            }
        }
    }

    FileDialog {
        id: openDialog
        title: "Open POF model"
        nameFilters: ["POF / PMF models (*.pof *.pmf)", "All files (*)"]
        onAccepted: doc.load(selectedFile)
    }
}
