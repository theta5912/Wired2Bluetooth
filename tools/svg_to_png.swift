// SVG를 정해진 크기의 PNG로 그린다. macOS의 NSImage가 SVG를 읽는다.
// 사용법: swift tools/svg_to_png.swift <입력.svg> <출력.png> <폭> [높이]. 높이를 빼면 정사각형이다
import AppKit

let args = CommandLine.arguments
guard args.count == 4 || args.count == 5, let width = Int(args[3]),
      let height = args.count == 5 ? Int(args[4]) : width,
      let image = NSImage(contentsOfFile: args[1]) else {
    FileHandle.standardError.write("사용법: svg_to_png.swift <입력.svg> <출력.png> <폭> [높이]\n".data(using: .utf8)!)
    exit(1)
}

let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: width, pixelsHigh: height, bitsPerSample: 8,
                           samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
                           colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
NSGraphicsContext.saveGraphicsState()
NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: rep)
image.draw(in: NSRect(x: 0, y: 0, width: width, height: height))
NSGraphicsContext.restoreGraphicsState()
try! rep.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: args[2]))
