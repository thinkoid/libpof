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
    color: "#0b0c0e"

    // "surface" | "wireframe" | "textured"
    property string renderMode: "surface"
    readonly property bool hasModel: doc.groupCount > 0

    // Targeting-computer palette + type. Everything is Iosevka, uppercase,
    // teal on near-black, with two greys for primary and secondary text.
    //
    // The family is resolved in main.cpp rather than named here: QML's font
    // type takes a single family and no style hint, so an absent Iosevka would
    // silently fall back to a proportional face.
    readonly property string mono: monoFamily
    readonly property color colPrimary: "#e7ebeb"
    readonly property color colDim: "#6f7678"
    readonly property color colAccent: "#3fd6c9"
    readonly property color colHair: Qt.rgba(1, 1, 1, 0.30)

    readonly property int fsTitle: 26
    readonly property int fsBody: 22
    readonly property int edgeMargin: 28

    Shortcut { sequence: "Escape"; onActivated: Qt.quit() }
    Shortcut { sequence: "O"; onActivated: openDialog.open() }

    // ---- reusable chrome pieces -------------------------------------------

    // A clickable render-mode word: teal when active, dim otherwise, brightening
    // on hover. Drawn from a bare Text -- owes nothing to any Controls style.
    component ModeLink: Text {
        id: link
        property string mode
        text: mode.toUpperCase()
        font.family: win.mono
        font.pointSize: win.fsBody
        color: win.renderMode === mode ? win.colAccent
             : mh.hovered ? win.colPrimary
             : win.colDim
        HoverHandler { id: mh }
        TapHandler { onTapped: win.renderMode = link.mode }
    }

    // A KEY:VALUE stat cell for the footer readout.
    component Stat: Row {
        property string label
        property string value
        spacing: 6
        Text {
            text: parent.label + ":"
            font.family: win.mono; font.pointSize: win.fsBody
            color: win.colDim
        }
        Text {
            text: parent.value
            font.family: win.mono; font.pointSize: win.fsBody
            color: win.colPrimary
        }
    }

    // A KEY ACTION control hint (teal key, dim action).
    component Hint: Row {
        property string key
        property string action
        spacing: 6
        Text {
            text: parent.key
            font.family: win.mono; font.pointSize: win.fsBody
            color: win.colAccent
        }
        Text {
            text: parent.action
            font.family: win.mono; font.pointSize: win.fsBody
            color: win.colDim
        }
    }

    // One L-bracket hugging a viewport-frame corner.
    component Bracket: Item {
        property bool atRight: false
        property bool atBottom: false
        width: 26
        height: 26
        Rectangle { // horizontal arm
            width: parent.width; height: 2
            x: 0
            y: parent.atBottom ? parent.height - height : 0
            color: win.colHair
        }
        Rectangle { // vertical arm
            width: 2; height: parent.height
            y: 0
            x: parent.atRight ? parent.width - width : 0
            color: win.colHair
        }
    }

    // ---- the 3D view -------------------------------------------------------

    View3D {
        id: view
        anchors.fill: parent

        environment: SceneEnvironment {
            backgroundMode: SceneEnvironment.Color
            clearColor: win.color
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

        DirectionalLight {
            eulerRotation: Qt.vector3d(-35, -60, 0)
            brightness: 1.0
        }
        DirectionalLight {
            eulerRotation: Qt.vector3d(15, 120, 0)
            brightness: 0.5
        }
        DirectionalLight {
            eulerRotation: Qt.vector3d(80, 0, 0)
            brightness: 0.25
        }
        PointLight {
            position: Qt.vector3d(-doc.radius * 1.5, doc.radius * 2.0,
                                  doc.radius * 1.2)
            brightness: 0.8
            constantFade: 1.0
            linearFade: 0.0
            quadraticFade: 0.0
        }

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

    // ---- HUD: line-work framing the void, text in the margins -------------

    // The viewport frame: brackets, edge range-ticks and centre crosshair sit
    // inside these margins; the header/footer text lives outside it.
    Item {
        id: frame
        anchors.fill: parent
        anchors.topMargin: 116
        anchors.bottomMargin: 116
        anchors.leftMargin: 46
        anchors.rightMargin: 46

        Bracket { anchors.left: parent.left; anchors.top: parent.top }
        Bracket {
            atRight: true
            anchors.right: parent.right; anchors.top: parent.top
        }
        Bracket {
            atBottom: true
            anchors.left: parent.left; anchors.bottom: parent.bottom
        }
        Bracket {
            atRight: true; atBottom: true
            anchors.right: parent.right; anchors.bottom: parent.bottom
        }

        // Range-ticks down each edge.
        Column {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            spacing: 22
            Repeater {
                model: 9
                Rectangle { width: 11; height: 1; color: win.colHair }
            }
        }
        Column {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 22
            Repeater {
                model: 9
                Rectangle {
                    width: 11; height: 1; color: win.colHair
                    anchors.right: parent.right
                }
            }
        }

        // Centre crosshair.
        Item {
            anchors.centerIn: parent
            width: 18; height: 18
            Rectangle {
                anchors.centerIn: parent
                width: parent.width; height: 1; color: win.colHair
            }
            Rectangle {
                anchors.centerIn: parent
                width: 1; height: parent.height; color: win.colHair
            }
        }
    }

    // Top-left: title + state.
    Column {
        anchors.left: parent.left; anchors.top: parent.top
        anchors.margins: edgeMargin
        spacing: 5
        Text {
            text: win.hasModel
                  ? "POFVIEW // " + doc.fileName.toUpperCase()
                  : "POFVIEW"
            font.family: win.mono; font.pointSize: win.fsTitle
            color: win.colPrimary
        }
        Text {
            text: doc.status
            font.family: win.mono; font.pointSize: win.fsBody
            color: win.colDim
        }
    }

    // Top-right: render-mode selector.
    Row {
        anchors.right: parent.right; anchors.top: parent.top
        anchors.margins: edgeMargin
        spacing: 14
        Text {
            text: "VIEW /"
            font.family: win.mono; font.pointSize: win.fsBody
            color: win.colAccent
        }
        ModeLink { mode: "surface" }
        ModeLink { mode: "wireframe" }
        ModeLink { mode: "textured" }
    }

    // Bottom-left, upper row: the open action with a rule under it.
    Column {
        anchors.left: parent.left; anchors.bottom: parent.bottom
        anchors.leftMargin: edgeMargin; anchors.bottomMargin: 62
        spacing: 8
        Row {
            spacing: 0
            Text {
                text: "[O] "
                font.family: win.mono; font.pointSize: win.fsBody
                color: win.colAccent
            }
            Text {
                text: "OPEN MODEL"
                font.family: win.mono; font.pointSize: win.fsBody
                color: openHH.hovered ? win.colPrimary : win.colDim
            }
            HoverHandler { id: openHH }
            TapHandler { onTapped: openDialog.open() }
        }
        Rectangle { width: 260; height: 1; color: win.colHair }
    }

    // Bottom-left, lower row: the file/geometry readout.
    Row {
        anchors.left: parent.left; anchors.bottom: parent.bottom
        anchors.leftMargin: edgeMargin; anchors.bottomMargin: edgeMargin
        spacing: 24
        Stat { label: "FILE";  value: win.hasModel ? doc.fileName : "—" }
        Stat {
            label: "SIZE"
            value: win.hasModel ? Math.round(doc.fileSize / 1024) + " KB" : "—"
        }
        Stat { label: "TRIS";  value: win.hasModel ? "" + doc.triangleCount : "—" }
        Stat { label: "VERTS"; value: win.hasModel ? "" + doc.vertexCount : "—" }
    }

    // Bottom-right: control legend.
    Row {
        anchors.right: parent.right; anchors.bottom: parent.bottom
        anchors.rightMargin: edgeMargin; anchors.bottomMargin: edgeMargin
        spacing: 22
        Hint { key: "DRAG";  action: "ORBIT" }
        Hint { key: "WHEEL"; action: "ZOOM" }
        Hint { key: "ESC";   action: "QUIT" }
    }

    FileDialog {
        id: openDialog
        title: "Open POF model"
        nameFilters: ["POF / PMF models (*.pof *.pmf)", "All files (*)"]
        onAccepted: doc.load(selectedFile)
    }
}
