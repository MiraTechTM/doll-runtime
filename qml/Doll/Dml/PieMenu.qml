import QtQuick
import QtQuick.Controls

// A pie that opens outward. Each slice is text, an icon, or both.
// icon is a Glyph name, or a short mark such as "+". iconSource is a picture.
// tip is the hover line. mode is "auto", "icon", "text", or "both".
// Children of the slice under the pointer open on the next ring.
// openAt(x, y) uses overlay coordinates. openOn(item, x, y) maps from that item.
Popup {
    id: root

    property var items: []
    property string title: ""

    property int holeRadius: 36
    property int ringThickness: 86
    property int ringGap: 12
    property int outerMargin: 56

    property color ink: "#e8e6e3"
    property color hotInk: "#1a1206"
    property color dimInk: "#5c5c5c"
    property color fillColor: "#221c16"
    property color hotFill: "#ffb454"
    property color lineColor: "#6a5a40"
    property color hotLine: "#ffd18a"
    property color centerColor: "#100e0c"
    property color groundColor: "#0c0b0a"

    signal triggered(var item)

    parent: Overlay.overlay
    modal: false
    focus: true
    padding: 0
    leftInset: 0
    rightInset: 0
    topInset: 0
    bottomInset: 0
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    popupType: Popup.Item
    z: 160000
    font.family: "Fira Sans"
    font.pixelSize: 12

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 1; to: 1; duration: 1 }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; from: 1; to: 1; duration: 1 }
    }

    property var trail: []
    property var cells: []
    property int rings: 0
    property string builtKey: ""
    property int hotLevel: -1
    property int hotIndex: -1
    property string tipShown: ""
    property bool tipOpen: false
    property real centerX: 0
    property real centerY: 0
    property real fromX: 0
    property real fromY: 0
    property bool live: false
    property bool swallowRelease: false

    readonly property real reach: {
        if (rings <= 0) return holeRadius
        return holeRadius + rings * ringThickness + (rings - 1) * ringGap
    }
    readonly property real cx: width / 2
    readonly property real cy: height / 2

    width: (reach + outerMargin) * 2
    height: width
    x: centerX - width / 2
    y: centerY - height / 2

    background: Rectangle { color: "transparent" }

    onTrailChanged: syncTrail()
    onItemsChanged: {
        builtKey = ""
        hotLevel = -1
        hotIndex = -1
        tipOpen = false
        if (trail.length) trail = []
        else build()
    }
    onHotLevelChanged: {
        if (wheel) wheel.requestPaint()
        armTip()
    }
    onHotIndexChanged: {
        if (wheel) wheel.requestPaint()
        armTip()
    }
    onCellsChanged: if (wheel) wheel.requestPaint()
    onFillColorChanged: if (wheel) wheel.requestPaint()
    onHotFillChanged: if (wheel) wheel.requestPaint()
    onLineColorChanged: if (wheel) wheel.requestPaint()
    onHotLineChanged: if (wheel) wheel.requestPaint()
    onGroundColorChanged: if (wheel) wheel.requestPaint()
    onOpened: if (wheel) wheel.requestPaint()

    function refresh() {
        builtKey = ""
        build()
    }

    function openAt(px, py) {
        var overlay = Overlay.overlay
        if (overlay && parent !== overlay) parent = overlay
        fromX = px
        fromY = py
        var edge = holeRadius + ringThickness + 8
        var nx = px
        var ny = py
        if (overlay && overlay.width > edge * 2 && overlay.height > edge * 2) {
            nx = Math.max(edge, Math.min(px, overlay.width - edge))
            ny = Math.max(edge, Math.min(py, overlay.height - edge))
        }
        centerX = nx
        centerY = ny
        hotLevel = -1
        hotIndex = -1
        tipOpen = false
        tipWait.stop()
        live = false
        swallowRelease = pieMouse.pressed
        builtKey = ""
        if (trail.length) trail = []
        else build()
        open()
    }

    function openOn(from, mx, my) {
        var overlay = Overlay.overlay
        if (!overlay || !from) return
        var p = from.mapToItem(overlay, mx, my)
        openAt(p.x, p.y)
    }

    function norm(a) {
        var t = a % (Math.PI * 2)
        if (t < 0) t += Math.PI * 2
        return t
    }

    function inSweep(ang, start, sweep) {
        return norm(ang - start) <= sweep + 0.0008
    }

    function kidsOf(node) {
        if (!node || node.enabled === false) return []
        var k = node.children
        if (!k || !k.length) return []
        return k
    }

    function structureKey() {
        var list = items || []
        var parts = [list.length]
        for (var i = 0; i < trail.length; ++i) {
            var kids = kidsOf(list[trail[i]])
            if (!kids.length) break
            parts.push(trail[i] + "x" + kids.length)
            list = kids
        }
        return parts.join("/")
    }

    function syncTrail() {
        var key = structureKey()
        if (key !== builtKey) build()
        else if (wheel) wheel.requestPaint()
    }

    function iconFields(item) {
        var source = item && item.iconSource ? String(item.iconSource) : ""
        var icon = item && item.icon ? String(item.icon) : ""
        var glyph = ""
        var literal = ""
        if (!source.length && icon.length) {
            if (/^[a-z][A-Za-z0-9]*$/.test(icon)) glyph = icon
            else literal = icon
        }
        return { source: source, glyph: glyph, literal: literal }
    }

    function resolveLook(item, chord, icons) {
        var icon = icons.source.length > 0 || icons.glyph.length > 0 || icons.literal.length > 0
        var text = !!(item && item.text && String(item.text).length)
        var mode = item && item.mode ? String(item.mode) : "auto"
        var look = "text"
        if (mode === "icon") look = "icon"
        else if (mode === "text") look = "text"
        else if (mode === "both") look = "both"
        else look = icon && text ? "both" : (icon ? "icon" : "text")
        if (look === "both" && (!icon || !text)) look = icon ? "icon" : "text"
        if (look === "icon" && !icon) look = text ? "text" : "icon"
        if (look === "text" && !text && icon) look = "icon"
        if (look === "both" && chord < 58) look = icon ? "icon" : "text"
        return look
    }

    function resolveTip(item, look, chord) {
        if (item && item.tip && String(item.tip).length) return String(item.tip)
        var text = item && item.text ? String(item.text) : ""
        if (!text.length) return ""
        if (look === "icon") return text
        if (text.length * 7 > chord - 8) return text
        return ""
    }

    function layout(list, level, parentMid) {
        var n = list.length
        var sweep
        var start
        if (level === 0) {
            sweep = (Math.PI * 2) / n
            start = -Math.PI / 2 - sweep / 2
        } else {
            var prefer = 50 * Math.PI / 180
            var cap = 76 * Math.PI / 180
            var floor = 34 * Math.PI / 180
            sweep = Math.min(cap, Math.max(floor, prefer))
            if (sweep * n > Math.PI * 2) sweep = (Math.PI * 2) / n
            start = parentMid - (sweep * n) / 2
        }
        var inner = holeRadius + level * (ringThickness + ringGap)
        var outer = inner + ringThickness
        var midR = (inner + outer) / 2
        var out = []
        for (var i = 0; i < n; ++i) {
            var a0 = start + i * sweep
            out.push({
                start: a0,
                sweep: sweep,
                mid: a0 + sweep / 2,
                inner: inner,
                outer: outer,
                midR: midR
            })
        }
        return out
    }

    function makeCell(item, level, index, g) {
        if (!item) item = {}
        var chord = 2 * g.midR * Math.sin(Math.min(g.sweep, Math.PI) / 2)
        chord = Math.min(chord * 0.78, (g.outer - g.inner) + 8)
        if (chord < 20) chord = 20
        var icons = iconFields(item)
        var look = resolveLook(item, chord, icons)
        var kids = kidsOf(item)
        return {
            level: level,
            index: index,
            start: g.start,
            sweep: g.sweep,
            mid: g.mid,
            inner: g.inner,
            outer: g.outer,
            midR: g.midR,
            chord: chord,
            enabled: item.enabled !== false,
            hasKids: kids.length > 0,
            look: look,
            tip: resolveTip(item, look, chord),
            text: item.text ? String(item.text) : "",
            source: icons.source,
            glyph: icons.glyph,
            literal: icons.literal
        }
    }

    function build() {
        var next = []
        var list = items || []
        var level = 0
        var parentMid = 0
        var depth = 0
        if (list.length) {
            while (level < 8) {
                var geoms = layout(list, level, parentMid)
                for (var i = 0; i < list.length; ++i)
                    next.push(makeCell(list[i], level, i, geoms[i]))
                depth = level + 1
                if (level >= trail.length) break
                var kids = kidsOf(list[trail[level]])
                if (!kids.length) break
                parentMid = geoms[trail[level]].mid
                list = kids
                level++
            }
        }
        builtKey = structureKey()
        rings = depth
        cells = next
    }

    function itemAt(level, index) {
        var list = items || []
        for (var i = 0; i < level; ++i) {
            var kids = kidsOf(list[trail[i]])
            if (!kids.length) return null
            list = kids
        }
        return list[index] || null
    }

    function sameTrail(a, b) {
        if (!a || !b || a.length !== b.length) return false
        for (var i = 0; i < a.length; ++i)
            if (a[i] !== b[i]) return false
        return true
    }

    function setTrail(next) {
        if (sameTrail(trail, next)) {
            if (wheel) wheel.requestPaint()
            return
        }
        trail = next
    }

    function pick(x, y) {
        var dx = x - cx
        var dy = y - cy
        var r = Math.sqrt(dx * dx + dy * dy)
        if (r <= holeRadius) return { kind: "center" }
        var ang = Math.atan2(dy, dx)
        var found = null
        var list = cells
        for (var i = 0; i < list.length; ++i) {
            var c = list[i]
            if (r < c.inner - 1 || r > c.outer + 1) continue
            if (inSweep(ang, c.start, c.sweep))
                found = { kind: "slice", level: c.level, index: c.index }
        }
        if (found) return found
        if (r <= reach + 2) return { kind: "gap" }
        return { kind: "out" }
    }

    function hoverAt(x, y) {
        var hit = pick(x, y)
        if (!hit || hit.kind === "out" || hit.kind === "gap") return
        if (hit.kind === "center") {
            hotLevel = -1
            hotIndex = -1
            setTrail([])
            return
        }
        var item = itemAt(hit.level, hit.index)
        if (!item || item.enabled === false) return
        hotLevel = hit.level
        hotIndex = hit.index
        var next = []
        for (var i = 0; i < hit.level; ++i) next.push(trail[i])
        next.push(hit.index)
        setTrail(next)
    }

    function activateAt(x, y) {
        var hit = pick(x, y)
        if (!hit || hit.kind === "center" || hit.kind === "out") {
            close()
            return
        }
        if (hit.kind !== "slice") return
        var item = itemAt(hit.level, hit.index)
        if (!item || item.enabled === false) return
        var kids = kidsOf(item)
        triggered(item)
        if (!kids.length) close()
    }

    function hotCell() {
        var list = cells
        for (var i = 0; i < list.length; ++i) {
            if (list[i].level === hotLevel && list[i].index === hotIndex) return list[i]
        }
        return null
    }

    function armTip() {
        tipOpen = false
        tipWait.stop()
        var c = hotCell()
        tipShown = c && c.enabled ? c.tip : ""
        if (tipShown.length) tipWait.restart()
    }

    function wedge(ctx, c, a0, a1) {
        ctx.beginPath()
        ctx.arc(cx, cy, c.outer, a0, a1, false)
        ctx.arc(cx, cy, c.inner, a1, a0, true)
        ctx.closePath()
    }

    function paintWheel() {
        var ctx = wheel.getContext("2d")
        if (!ctx) return
        var dpr = wheel.dpr > 0 ? wheel.dpr : 1
        ctx.setTransform(1, 0, 0, 1, 0, 0)
        ctx.clearRect(0, 0, wheel.width * dpr + 2, wheel.height * dpr + 2)
        ctx.setTransform(dpr, 0, 0, dpr, 0, 0)
        if (rings <= 0) return

        var rootOuter = holeRadius + ringThickness
        ctx.beginPath()
        ctx.arc(cx, cy, rootOuter + 7, 0, Math.PI * 2, false)
        ctx.fillStyle = "rgba(0,0,0,0.42)"
        ctx.fill()
        ctx.beginPath()
        ctx.arc(cx, cy, rootOuter, 0, Math.PI * 2, false)
        ctx.fillStyle = groundColor
        ctx.fill()

        var list = cells
        for (var pass = 0; pass < 2; ++pass) {
            for (var i = 0; i < list.length; ++i) {
                var c = list[i]
                var gap = 0.045
                if (c.sweep < gap * 4) gap = c.sweep * 0.12
                var a0 = c.start + (pass === 0 ? 0 : gap)
                var a1 = c.start + c.sweep - (pass === 0 ? 0 : gap)
                if (a1 <= a0) continue
                var hot = c.enabled && c.level === hotLevel && c.index === hotIndex
                var along = !hot && c.enabled && c.level < trail.length && trail[c.level] === c.index
                wedge(ctx, c, a0, a1)
                if (pass === 0) {
                    ctx.fillStyle = groundColor
                    ctx.fill()
                    continue
                }
                ctx.fillStyle = !c.enabled ? "#161412" : (hot ? hotFill : (along ? "#3a2e1c" : fillColor))
                ctx.fill()
                ctx.lineWidth = 1.5
                ctx.strokeStyle = !c.enabled ? "#2c2a28" : ((hot || along) ? hotLine : lineColor)
                ctx.stroke()
                if (!c.hasKids) continue
                var r = c.outer - 14
                ctx.save()
                ctx.translate(cx + Math.cos(c.mid) * r, cy + Math.sin(c.mid) * r)
                ctx.rotate(c.mid)
                ctx.fillStyle = hot ? hotInk : "#c4b496"
                ctx.beginPath()
                ctx.moveTo(5, 0)
                ctx.lineTo(-3.2, -3.6)
                ctx.lineTo(-3.2, 3.6)
                ctx.closePath()
                ctx.fill()
                ctx.restore()
            }
        }
    }

    contentItem: Item {
        Canvas {
            id: wheel
            anchors.fill: parent
            z: 1
            property real dpr: Screen.devicePixelRatio
            renderStrategy: Canvas.Immediate
            onDprChanged: fit()
            onWidthChanged: fit()
            onHeightChanged: fit()
            onPaint: root.paintWheel()
            function fit() {
                var d = dpr > 0 ? dpr : 1
                var w = Math.max(1, Math.round(width * d))
                var h = Math.max(1, Math.round(height * d))
                if (canvasSize.width !== w || canvasSize.height !== h)
                    canvasSize = Qt.size(w, h)
                requestPaint()
            }
            Component.onCompleted: fit()
        }

        Repeater {
            model: root.cells
            delegate: Item {
                id: mark
                required property var modelData
                property bool hot: modelData.enabled && root.hotLevel === modelData.level && root.hotIndex === modelData.index
                property color markInk: !modelData.enabled ? root.dimInk : (hot ? root.hotInk : root.ink)
                z: 2
                x: root.cx + Math.cos(modelData.mid) * modelData.midR - width / 2
                y: root.cy + Math.sin(modelData.mid) * modelData.midR - height / 2
                width: modelData.chord
                height: Math.max(24, root.ringThickness - 36)

                Column {
                    anchors.centerIn: parent
                    width: parent.width
                    spacing: 2

                    Image {
                        visible: modelData.look !== "text" && modelData.source.length > 0
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: modelData.look === "both" ? 18 : 22
                        height: width
                        source: modelData.source
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                    }
                    Glyph {
                        visible: modelData.look !== "text" && modelData.glyph.length > 0
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: modelData.look === "both" ? 18 : 22
                        height: width
                        name: modelData.glyph
                        ink: mark.markInk
                        renderStrategy: Canvas.Immediate
                    }
                    Text {
                        visible: modelData.look !== "text" && modelData.literal.length > 0
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: modelData.literal
                        color: mark.markInk
                        font.pixelSize: modelData.look === "both" ? 14 : 18
                    }
                    Text {
                        visible: modelData.look !== "icon" && modelData.text.length > 0
                        width: mark.width
                        text: modelData.text
                        color: mark.markInk
                        font.pixelSize: modelData.look === "both" ? 11 : 12
                        font.family: "Fira Sans"
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        maximumLineCount: modelData.look === "text" ? 2 : 1
                        elide: Text.ElideRight
                    }
                }
            }
        }

        Rectangle {
            id: hub
            z: 3
            width: Math.max(28, root.holeRadius * 2 - 10)
            height: width
            radius: width / 2
            x: root.cx - width / 2
            y: root.cy - height / 2
            color: root.centerColor
            border.width: 1.5
            border.color: root.lineColor

            Text {
                anchors.centerIn: parent
                width: parent.width - 8
                text: root.title
                color: root.ink
                font.pixelSize: 11
                font.family: "Fira Sans"
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                wrapMode: Text.WordWrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }
        }

        Rectangle {
            id: tipBox
            z: 6
            visible: root.tipOpen && root.tipShown.length > 0
            radius: 6
            color: "#141414"
            border.color: "#2a2a2a"
            border.width: 1
            width: tipLabel.implicitWidth + 16
            height: tipLabel.implicitHeight + 8
            x: root.tipSpot.x
            y: root.tipSpot.y

            Text {
                id: tipLabel
                anchors.centerIn: parent
                text: root.tipShown
                color: root.ink
                font.pixelSize: 12
                font.family: "Fira Sans"
            }
        }

        MouseArea {
            id: pieMouse
            anchors.fill: parent
            z: 7
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onPositionChanged: function (mouse) {
                if (!root.opened) return
                var overlay = Overlay.overlay
                if (!root.live && overlay) {
                    var g = mapToItem(overlay, mouse.x, mouse.y)
                    var dx = g.x - root.fromX
                    var dy = g.y - root.fromY
                    if (dx * dx + dy * dy < 25) return
                    root.live = true
                }
                root.hoverAt(mouse.x, mouse.y)
            }
            onClicked: function (mouse) {
                if (root.swallowRelease) {
                    root.swallowRelease = false
                    return
                }
                root.activateAt(mouse.x, mouse.y)
            }
        }
    }

    // The line sits just outside the slice, so it is not under the pointer.
    readonly property point tipSpot: {
        var c = hotCell()
        if (!c || !tipShown.length || !tipBox) return Qt.point(0, 0)
        var ux = Math.cos(c.mid)
        var uy = Math.sin(c.mid)
        var extra = Math.abs(ux) * tipBox.width / 2 + Math.abs(uy) * tipBox.height / 2
        var dist = c.outer + 8 + extra
        var tx = cx + ux * dist - tipBox.width / 2
        var ty = cy + uy * dist - tipBox.height / 2
        var limitX = Math.max(4, width - tipBox.width - 4)
        var limitY = Math.max(4, height - tipBox.height - 4)
        return Qt.point(Math.max(4, Math.min(tx, limitX)), Math.max(4, Math.min(ty, limitY)))
    }

    Timer {
        id: tipWait
        interval: 380
        onTriggered: root.tipOpen = root.tipShown.length > 0
    }
}
