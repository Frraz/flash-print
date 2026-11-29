import QtQuick
import FlashPrint
import QtQuick.Shapes

// Renders a 24×24 SVG path, stroke-scaled so lines stay crisp at any size.
Item {
    id: icon
    property string path
    property color color: Theme.pal.text
    property real stroke: 1.7
    property bool filled: false
    property bool dashed: false

    implicitWidth: 18
    implicitHeight: 18

    Shape {
        width: 24
        height: 24
        preferredRendererType: Shape.CurveRenderer
        transform: Scale { xScale: icon.width / 24; yScale: icon.height / 24 }

        ShapePath {
            strokeColor: icon.filled ? "transparent" : icon.color
            strokeWidth: icon.stroke * 24 / Math.max(1, icon.width)
            fillColor: icon.filled ? icon.color : "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            strokeStyle: icon.dashed ? ShapePath.DashLine : ShapePath.SolidLine
            dashPattern: [2.2, 2.2]
            PathSvg { path: icon.path }
        }
    }
}
