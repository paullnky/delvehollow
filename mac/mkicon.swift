// Erzeugt das Programmsymbol für den Mac aus dem Symbol der Android-App (Bruchstein-Textur, 16 x 16 Bildpunkte).
// Aufruf (nur nötig, wenn sich das Symbol ändert; das Ergebnis mac/Delvehollow.icns liegt im Projekt):
//   swift mac/mkicon.swift app/src/main/res/mipmap-xxxhdpi/ic_launcher_background.png /tmp/Delvehollow.iconset
//   iconutil -c icns /tmp/Delvehollow.iconset -o mac/Delvehollow.icns
// Form wie bei macOS üblich: abgerundetes Quadrat mit Rand in einer Fläche von 1024 x 1024, die Textur mit harten Kanten.
import AppKit

let args = CommandLine.arguments
guard args.count == 3, let src = NSImage(contentsOfFile: args[1]),
      let srcCg = src.cgImage(forProposedRect: nil, context: nil, hints: nil) else {
    FileHandle.standardError.write("Aufruf: swift mkicon.swift QUELLE.png ZIEL.iconset\n".data(using: .utf8)!)
    exit(1)
}
let outDir = args[2]
try? FileManager.default.createDirectory(atPath: outDir, withIntermediateDirectories: true)

func context(_ n: Int) -> CGContext {
    return CGContext(data: nil, width: n, height: n, bitsPerComponent: 8, bytesPerRow: 0, space: CGColorSpace(name: CGColorSpace.sRGB)!,
                     bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!
}
// Vorlage in 1024: Textur in 832 x 832 (52 Punkte je Bildpunkt der Textur), Rand 96, Ecken mit Radius 186
let master = context(1024)
let rect = CGRect(x: 96, y: 96, width: 832, height: 832)
let shape = CGPath(roundedRect: rect, cornerWidth: 186, cornerHeight: 186, transform: nil)
master.saveGState()
master.setShadow(offset: CGSize(width: 0, height: -10), blur: 22, color: CGColor(red: 0, green: 0, blue: 0, alpha: 0.35))
master.addPath(shape)
master.setFillColor(CGColor(red: 0.40, green: 0.37, blue: 0.36, alpha: 1))
master.fillPath()
master.restoreGState()
master.saveGState()
master.addPath(shape)
master.clip()
master.interpolationQuality = .none
master.draw(srcCg, in: rect)
// leichter Glanz oben und Schatten unten, damit die Fläche nicht platt wirkt
let colors = [CGColor(red: 1, green: 1, blue: 1, alpha: 0.16), CGColor(red: 1, green: 1, blue: 1, alpha: 0.0),
              CGColor(red: 0, green: 0, blue: 0, alpha: 0.18)] as CFArray
let grad = CGGradient(colorsSpace: CGColorSpace(name: CGColorSpace.sRGB)!, colors: colors, locations: [0.0, 0.45, 1.0])!
master.drawLinearGradient(grad, start: CGPoint(x: 0, y: rect.maxY), end: CGPoint(x: 0, y: rect.minY), options: [])
master.restoreGState()
master.addPath(CGPath(roundedRect: rect.insetBy(dx: 2, dy: 2), cornerWidth: 184, cornerHeight: 184, transform: nil))
master.setStrokeColor(CGColor(red: 0, green: 0, blue: 0, alpha: 0.30))
master.setLineWidth(4)
master.strokePath()
let masterImg = master.makeImage()!

func write(_ px: Int, _ name: String) {
    let c = context(px)
    c.interpolationQuality = .high
    c.draw(masterImg, in: CGRect(x: 0, y: 0, width: px, height: px))
    let rep = NSBitmapImageRep(cgImage: c.makeImage()!)
    try! rep.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: outDir + "/" + name))
}
for (pt, scale) in [(16, 1), (16, 2), (32, 1), (32, 2), (128, 1), (128, 2), (256, 1), (256, 2), (512, 1), (512, 2)] {
    write(pt * scale, "icon_\(pt)x\(pt)" + (scale == 2 ? "@2x" : "") + ".png")
}
print("ok: \(outDir)")
