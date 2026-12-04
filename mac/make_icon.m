/* EZScoring 2.4-r18 icon generator: draws the app icon (indigo squircle,
   gold motion arc, chalk dust, gymnast pictogram, beam, LED scoreboard)
   into a 1024x1024 PNG.  Usage: make_icon <output.png>                 */
#import <Cocoa/Cocoa.h>

static NSColor *rgb(unsigned hex, CGFloat a)
  {
  return [NSColor colorWithSRGBRed:((hex >> 16) & 0xFF) / 255.0
                             green:((hex >> 8) & 0xFF) / 255.0
                              blue:(hex & 0xFF) / 255.0
                             alpha:a];
  }

static NSBezierPath *limb(CGFloat x1, CGFloat y1,
                          CGFloat cx1, CGFloat cy1,
                          CGFloat cx2, CGFloat cy2,
                          CGFloat x2, CGFloat y2, CGFloat w)
  {
  NSBezierPath *p = [NSBezierPath bezierPath];
  [p moveToPoint:NSMakePoint(x1, y1)];
  [p curveToPoint:NSMakePoint(x2, y2)
    controlPoint1:NSMakePoint(cx1, cy1)
    controlPoint2:NSMakePoint(cx2, cy2)];
  p.lineWidth = w;
  p.lineCapStyle = NSLineCapStyleRound;
  return p;
  }

int main(int argc, char *argv[])
  {
  @autoreleasepool
    {
    if (argc < 2) { fprintf(stderr, "usage: make_icon out.png\n"); return 1; }

    NSBitmapImageRep *rep = [[NSBitmapImageRep alloc]
        initWithBitmapDataPlanes:NULL pixelsWide:1024 pixelsHigh:1024
        bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO
        colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
    NSGraphicsContext *ctx = [NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
    [NSGraphicsContext saveGraphicsState];
    [NSGraphicsContext setCurrentContext:ctx];

    /* squircle clip and background (coordinates are y-up)            */
    NSBezierPath *squircle = [NSBezierPath bezierPathWithRoundedRect:
        NSMakeRect(0, 0, 1024, 1024) xRadius:232 yRadius:232];
    [squircle addClip];
    [rgb(0x2B2F8C, 1) setFill];
    NSRectFill(NSMakeRect(0, 0, 1024, 1024));
    [rgb(0x3A40A8, 1) setFill];
    [[NSBezierPath bezierPathWithOvalInRect:
        NSMakeRect(290 - 526, 785 - 526, 1052, 1052)] fill];

    /* gold motion arc */
    NSBezierPath *arc = limb(148, 210, 239, 620, 740, 791, 961, 620, 40);
    [rgb(0xF5A623, 1) setStroke];
    [arc stroke];

    /* chalk dust: a dense but faint cloud near the top of the arc    */
    srand48(11);
    for (int i = 0; i < 30; i++)
      {
      double dx = (drand48() + drand48() - 1.0) * 150.0;
      double dy = (drand48() + drand48() - 1.0) * 120.0;
      double r  = 5.0 + drand48() * 10.0;
      double a  = 0.20 + drand48() * 0.28;
      [rgb(0xFFFFFF, a) setFill];
      [[NSBezierPath bezierPathWithOvalInRect:
          NSMakeRect(876 + dx - r, 799 + dy - r, r * 2, r * 2)] fill];
      }

    /* beam */
    [rgb(0x2FD4C2, 1) setFill];
    [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(125, 342, 774, 28)
                                     xRadius:14 yRadius:14] fill];

    /* gymnast pictogram */
    [rgb(0xFFFFFF, 1) setFill];
    [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(654 - 48, 774 - 48, 96, 96)] fill];
    [rgb(0xFFFFFF, 1) setStroke];
    [limb(631, 700, 597, 643, 546, 597, 495, 569, 57) stroke];   /* torso */
    [limb(472, 808, 535, 728, 648, 677, 791, 694, 37) stroke];   /* arms  */
    [limb(495, 569, 415, 529, 324, 523, 239, 552, 48) stroke];   /* front leg */
    [limb(495, 569, 552, 506, 643, 472, 734, 478, 48) stroke];   /* back leg  */

    /* scoreboard chip */
    NSBezierPath *chip = [NSBezierPath bezierPathWithRoundedRect:
        NSMakeRect(307, 120, 410, 159) xRadius:34 yRadius:34];
    [rgb(0x10153A, 1) setFill];
    [chip fill];
    [rgb(0x5A60D8, 1) setStroke];
    chip.lineWidth = 3;
    [chip stroke];

    /* LED digits */
    NSDictionary *attrs = @{
      NSFontAttributeName : [NSFont fontWithName:@"Menlo-Bold" size:88] ?:
                            [NSFont monospacedSystemFontOfSize:88 weight:NSFontWeightBold],
      NSForegroundColorAttributeName : rgb(0x7CF7B2, 1) };
    NSAttributedString *digits = [[NSAttributedString alloc]
        initWithString:@"9.950" attributes:attrs];
    NSSize ds = [digits size];
    [digits drawAtPoint:NSMakePoint(512 - ds.width / 2,
                                    199.5 - ds.height / 2)];

    [ctx flushGraphics];
    [NSGraphicsContext restoreGraphicsState];

    NSData *png = [rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
    if (![png writeToFile:[NSString stringWithUTF8String:argv[1]] atomically:YES])
      { fprintf(stderr, "could not write %s\n", argv[1]); return 1; }
    }
  return 0;
  }
