/*****************************************************************************
/*
/*                    E Z S C O R E   G U I   ( m a c O S )
/*
/*       COPYRIGHT (c) 1993 Tim McCoy,  All rights reserved.
/*
/*   2.4-r12: native Cocoa window for EZScoring.  The window shows the
/*   program output in a scrolling monospaced view with a command field
/*   below it.  The original C engine runs unmodified as a subprocess
/*   (Contents/Resources/ezscoring) working in ~/.EZScoring (2.4-r19;
/*   formerly ~/Documents/EZScoring).
/*   Up and down arrows in the command field recall the last 100 commands, kept between launches.
/*   2.4-r13: standard menu bar.  File Open/Save drive the engine's
/*   '<' and '>' commands; the Help menu is built from ezscoring.hlp and
/*   choosing a topic prints that command's instructions in the window.
/*
/*****************************************************************************/

#import <Cocoa/Cocoa.h>

/* the command field's cell: the text, the placeholder and the cursor all start */
/* to the right of the mark, which sits inside the field's rectangle            */
@interface PromptCell : NSTextFieldCell
@end
@implementation PromptCell
- (NSRect)clearOfMark:(NSRect)r
  {
  r.origin.x += 30;
  r.size.width -= 30;
  return r;
  }
- (NSRect)drawingRectForBounds:(NSRect)r { return [self clearOfMark:[super drawingRectForBounds:r]]; }
- (NSRect)titleRectForBounds:(NSRect)r   { return [self clearOfMark:[super titleRectForBounds:r]]; }
@end

/* the results pane: a plain click (no drag, nothing selected) tells the controller, */
/* which moves the cursor to the detached command field                              */
@interface OutputView : NSTextView
@property (copy) void (^plainClick)(void);
@end

@implementation OutputView
- (void)mouseDown:(NSEvent *)event
  {
  [super mouseDown:event];                 /* runs until the button is released */
  if (self.selectedRange.length == 0 && self.plainClick)
    self.plainClick();
  }
@end

@interface EZController : NSObject <NSApplicationDelegate, NSWindowDelegate,
                                    NSTextFieldDelegate>
@property (strong) NSWindow      *window;
@property (strong) NSTextView    *output;
@property (strong) NSTextField   *input;
@property (strong) NSScrollView  *scrollView;
@property (assign) CGFloat        fontSize;
@property (strong) NSTask        *task;
@property (strong) NSPipe        *inPipe;
@property (strong) NSMutableArray<NSString *> *history;
@property (assign) NSInteger      historyPos;
@property (assign) BOOL           quitting;
@property (strong) NSString      *workDir;
@property (strong) NSPanel       *entryPanel;   /* the detached command field */
@property (copy)   NSString      *termMode;     /* top, bottom or detach      */
@property (copy)   NSString      *dockMode;     /* top or bottom: where it returns to */
@end

@implementation EZController

- (NSString *)historyPath
{
  return [[NSHomeDirectory() stringByAppendingPathComponent:@".EZScoring"]
          stringByAppendingPathComponent:@".history"];
}

/* the program's mark (Tim's image, used as supplied) as a view of the given size */
- (NSImageView *)markViewWithSize:(CGFloat)size
  {
  NSString *path = [[NSBundle mainBundle] pathForResource:@"EZScoringMark" ofType:@"jpg"];
  NSImage *img = [[NSImage alloc] initWithContentsOfFile:path];
  NSImageView *v = [[NSImageView alloc] initWithFrame:NSMakeRect(0, 0, size, size)];
  v.image = img;
  v.imageScaling = NSImageScaleProportionallyUpOrDown;
  return v;
  }

/* tab stops every 8 characters, as in a terminal, so tabbed engine output lines up */
- (NSParagraphStyle *)tabStyle
  {
  NSMutableParagraphStyle *ps = [[NSMutableParagraphStyle alloc] init];
  CGFloat w = [@"M" sizeWithAttributes:@{ NSFontAttributeName : [self mono] }].width;
  ps.tabStops = @[];
  ps.defaultTabInterval = 8.0 * w;
  return ps;
  }

- (NSFont *)mono
  {
  if (self.fontSize < 9)
    {
    CGFloat saved = [[NSUserDefaults standardUserDefaults] floatForKey:@"fontSize"];
    self.fontSize = (saved >= 9 && saved <= 36) ? saved : 13.0;
    }
  return [NSFont monospacedSystemFontOfSize:self.fontSize weight:NSFontWeightRegular];
  }

/*****************************************************************************
/*  menu construction
/*****************************************************************************/

- (void)buildMenus
  {
  NSMenu *mainMenu = [[NSMenu alloc] init];

  /* application menu */
  NSMenuItem *appItem = [mainMenu addItemWithTitle:@"EZScoring" action:nil keyEquivalent:@""];
  NSMenu *appMenu = [[NSMenu alloc] initWithTitle:@"EZScoring"];
  [appMenu addItemWithTitle:@"About EZScoring"
                     action:@selector(orderFrontStandardAboutPanel:)
              keyEquivalent:@""];
  [appMenu addItem:[NSMenuItem separatorItem]];
  [appMenu addItemWithTitle:@"Hide EZScoring" action:@selector(hide:) keyEquivalent:@"h"];
  NSMenuItem *hideOthers = [appMenu addItemWithTitle:@"Hide Others"
                                              action:@selector(hideOtherApplications:)
                                       keyEquivalent:@"h"];
  hideOthers.keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagOption;
  [appMenu addItemWithTitle:@"Show All" action:@selector(unhideAllApplications:) keyEquivalent:@""];
  [appMenu addItem:[NSMenuItem separatorItem]];
  [appMenu addItemWithTitle:@"Quit EZScoring" action:@selector(terminate:) keyEquivalent:@"q"];
  appItem.submenu = appMenu;

  /* file menu */
  NSMenuItem *fileItem = [mainMenu addItemWithTitle:@"File" action:nil keyEquivalent:@""];
  NSMenu *fileMenu = [[NSMenu alloc] initWithTitle:@"File"];
  NSMenuItem *mi;
  mi = [fileMenu addItemWithTitle:@"Open Meet File…" action:@selector(openMeet:) keyEquivalent:@"o"];
  mi.target = self;
  [fileMenu addItem:[NSMenuItem separatorItem]];
  mi = [fileMenu addItemWithTitle:@"Save Meet Data" action:@selector(saveMeet:) keyEquivalent:@"s"];
  mi.target = self;
  mi = [fileMenu addItemWithTitle:@"Save Meet Data As…" action:@selector(saveMeetAs:) keyEquivalent:@"S"];
  mi.target = self;
  [fileMenu addItem:[NSMenuItem separatorItem]];
  mi = [fileMenu addItemWithTitle:@"Save as Template…" action:@selector(saveTemplate:) keyEquivalent:@""];
  mi.target = self;
  mi = [fileMenu addItemWithTitle:@"Update Template in Use" action:@selector(updateTemplate:) keyEquivalent:@""];
  mi.target = self;
  [fileMenu addItem:[NSMenuItem separatorItem]];
  [fileMenu addItemWithTitle:@"Close" action:@selector(performClose:) keyEquivalent:@"w"];
  fileItem.submenu = fileMenu;

  /* edit menu (standard responder chain actions) */
  NSMenuItem *editItem = [mainMenu addItemWithTitle:@"Edit" action:nil keyEquivalent:@""];
  NSMenu *editMenu = [[NSMenu alloc] initWithTitle:@"Edit"];
  [editMenu addItemWithTitle:@"Undo" action:@selector(undo:) keyEquivalent:@"z"];
  [editMenu addItemWithTitle:@"Redo" action:@selector(redo:) keyEquivalent:@"Z"];
  [editMenu addItem:[NSMenuItem separatorItem]];
  [editMenu addItemWithTitle:@"Cut" action:@selector(cut:) keyEquivalent:@"x"];
  [editMenu addItemWithTitle:@"Copy" action:@selector(copy:) keyEquivalent:@"c"];
  [editMenu addItemWithTitle:@"Paste" action:@selector(paste:) keyEquivalent:@"v"];
  [editMenu addItemWithTitle:@"Select All" action:@selector(selectAll:) keyEquivalent:@"a"];
  [editMenu addItem:[NSMenuItem separatorItem]];
  mi = [editMenu addItemWithTitle:@"Copy All Output" action:@selector(copyAllOutput:) keyEquivalent:@"c"];
  mi.keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagOption;
  mi.target = self;
  editItem.submenu = editMenu;

  /* view menu: text size */
  NSMenuItem *viewItem = [mainMenu addItemWithTitle:@"View" action:nil keyEquivalent:@""];
  NSMenu *viewMenu = [[NSMenu alloc] initWithTitle:@"View"];
  mi = [viewMenu addItemWithTitle:@"Bigger Text" action:@selector(textBigger:) keyEquivalent:@"+"];
  mi.target = self;
  mi = [viewMenu addItemWithTitle:@"Bigger Text" action:@selector(textBigger:) keyEquivalent:@"="];   /* \u2318= without Shift */
  mi.target = self;
  mi.hidden = YES;
  mi.allowsKeyEquivalentWhenHidden = YES;
  mi = [viewMenu addItemWithTitle:@"Smaller Text" action:@selector(textSmaller:) keyEquivalent:@"-"];
  mi.target = self;
  mi = [viewMenu addItemWithTitle:@"Actual Size" action:@selector(textActual:) keyEquivalent:@"0"];
  mi.target = self;
  [viewMenu addItem:[NSMenuItem separatorItem]];
  mi = [viewMenu addItemWithTitle:@"Command Field on Top" action:@selector(termTop:) keyEquivalent:@""];
  mi.target = self;
  mi = [viewMenu addItemWithTitle:@"Command Field on Bottom" action:@selector(termBottom:) keyEquivalent:@""];
  mi.target = self;
  mi = [viewMenu addItemWithTitle:@"Detach Command Field" action:@selector(termDetach:) keyEquivalent:@""];
  mi.target = self;
  viewItem.submenu = viewMenu;

  /* window menu */
  NSMenuItem *winItem = [mainMenu addItemWithTitle:@"Window" action:nil keyEquivalent:@""];
  NSMenu *winMenu = [[NSMenu alloc] initWithTitle:@"Window"];
  [winMenu addItemWithTitle:@"Minimize" action:@selector(performMiniaturize:) keyEquivalent:@"m"];
  [winMenu addItemWithTitle:@"Zoom" action:@selector(performZoom:) keyEquivalent:@""];
  [winMenu addItem:[NSMenuItem separatorItem]];
  [winMenu addItemWithTitle:@"Bring All to Front" action:@selector(arrangeInFront:) keyEquivalent:@""];
  winItem.submenu = winMenu;
  NSApp.windowsMenu = winMenu;

  /* help menu, built from the help file that ships in the bundle */
  NSMenuItem *helpItem = [mainMenu addItemWithTitle:@"Help" action:nil keyEquivalent:@""];
  NSMenu *helpMenu = [[NSMenu alloc] initWithTitle:@"Help"];
  mi = [helpMenu addItemWithTitle:@"EZScoring Help (all topics)"
                           action:@selector(helpTopics:) keyEquivalent:@"?"];
  mi.target = self;
  mi = [helpMenu addItemWithTitle:@"Every Command, In Detail"
                           action:@selector(helpAll:) keyEquivalent:@""];
  mi.target = self;
  [helpMenu addItem:[NSMenuItem separatorItem]];
  [self addHelpTopicsToMenu:helpMenu];
  helpItem.submenu = helpMenu;
  NSApp.helpMenu = helpMenu;

  [NSApp setMainMenu:mainMenu];
  }

/* parse ezscoring.hlp: 'TOPIC' lines are topics, '= name =' lines start  */
/* a section, which becomes a submenu of the Help menu                  */
- (void)addHelpTopicsToMenu:(NSMenu *)helpMenu
  {
  NSString *path = [[[NSBundle mainBundle] resourcePath]
                       stringByAppendingPathComponent:@"ezscoring.hlp"];
  NSString *text = [NSString stringWithContentsOfFile:path
                                             encoding:NSUTF8StringEncoding
                                                error:nil];
  if (!text)
    return;

  NSMenu *section = [[NSMenu alloc] initWithTitle:@"single character commands"];
  NSMenuItem *sectionItem = [helpMenu addItemWithTitle:@"single character commands"
                                                action:nil keyEquivalent:@""];
  sectionItem.submenu = section;

  for (NSString *line in [text componentsSeparatedByString:@"\n"])
    {
    if (![line hasPrefix:@"'"])
      continue;
    NSRange close = [line rangeOfString:@"'" options:0
                                  range:NSMakeRange(1, line.length - 1)];
    if (close.location == NSNotFound)
      continue;
    NSString *topic = [line substringWithRange:NSMakeRange(1, close.location - 1)];
    if ([topic hasPrefix:@"="])
      { /* a section header: start a new submenu */
      NSString *name = [[topic stringByReplacingOccurrencesOfString:@"=" withString:@""]
          stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceCharacterSet]];
      section = [[NSMenu alloc] initWithTitle:name];
      sectionItem = [helpMenu addItemWithTitle:name action:nil keyEquivalent:@""];
      sectionItem.submenu = section;
      }
    else
      {
      NSMenuItem *item = [section addItemWithTitle:topic
                                            action:@selector(helpTopic:)
                                     keyEquivalent:@""];
      item.target = self;
      item.representedObject = topic.lowercaseString;
      }
    }
  }

/*****************************************************************************
/*  menu actions
/*****************************************************************************/

- (void)helpTopics:(id)sender   { [self submitCommand:@"help"]; }
- (void)helpAll:(id)sender      { [self submitCommand:@"help -all"]; }

- (void)helpTopic:(NSMenuItem *)item
  {
  /* 2.4-r14: credits is its own display; run it rather than describe it */
  if ([item.representedObject isEqualToString:@"credits"])
    [self submitCommand:@"credits"];
  else
    [self submitCommand:[NSString stringWithFormat:@"help %@", item.representedObject]];
  }

- (void)openMeet:(id)sender
  {
  NSOpenPanel *panel = [NSOpenPanel openPanel];
  panel.directoryURL = [NSURL fileURLWithPath:self.workDir];
  panel.canChooseDirectories = NO;
  panel.allowsMultipleSelection = NO;
  [panel beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r)
    {
    if (r == NSModalResponseOK && panel.URL)
      [self submitCommand:[NSString stringWithFormat:@"< \"%@\"", panel.URL.path]];
    }];
  }

- (void)saveMeet:(id)sender
  {
  [self submitCommand:@">"];
  }

- (void)saveMeetAs:(id)sender
  {
  NSSavePanel *panel = [NSSavePanel savePanel];
  panel.directoryURL = [NSURL fileURLWithPath:self.workDir];
  panel.nameFieldStringValue = @"meet.ez2";
  [panel beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r)
    {
    if (r == NSModalResponseOK && panel.URL)
      [self submitCommand:[NSString stringWithFormat:@"> \"%@\"", panel.URL.path]];
    }];
  }

/* Edit > Copy All Output (Option-Command-C): the whole output pane to the clipboard */
- (void)copyAllOutput:(id)sender
  {
  NSPasteboard *pb = [NSPasteboard generalPasteboard];
  [pb clearContents];
  [pb setString:self.output.string forType:NSPasteboardTypeString];
  }

/* text size: \u2318+ and \u2318- (and \u2318= and \u23180 for the default); the size is remembered */
- (void)setTextSize:(CGFloat)size
  {
  self.fontSize = MAX(9.0, MIN(36.0, size));
  [[NSUserDefaults standardUserDefaults] setFloat:(float) self.fontSize forKey:@"fontSize"];
  NSFont *f = [self mono];
  self.input.font = f;
  self.output.font = f;
  [self.output.textStorage addAttribute:NSFontAttributeName value:f
                                  range:NSMakeRange(0, self.output.textStorage.length)];
  [self.output.textStorage addAttribute:NSParagraphStyleAttributeName value:[self tabStyle]
                                  range:NSMakeRange(0, self.output.textStorage.length)];
  [self placeEntry:self.termMode];
  [self.output scrollRangeToVisible:NSMakeRange(self.output.string.length, 0)];
  }

/* TERMinal TOP | BOTTOM | DETACH: where the command field sits.  It is a   */
/* docked strip above or below the output, or the only item of a floating  */
/* panel; the choice is remembered.                                        */
- (void)placeEntry:(NSString *)mode
  {
  NSView  *content = self.window.contentView;
  NSRect   cb = content.bounds;
  CGFloat  h = ceil(self.fontSize * 1.25) + 13;
  BOOL     hadFocus = (self.input.window.firstResponder == self.input.currentEditor) ||
                      self.input.window.firstResponder == self.input;

  if (![@[@"top", @"bottom", @"detach"] containsObject:mode])
    mode = @"top";
  self.termMode = mode;
  if (![mode isEqualToString:@"detach"])
    self.dockMode = mode;
  [[NSUserDefaults standardUserDefaults] setObject:self.termMode forKey:@"termMode"];
  [[NSUserDefaults standardUserDefaults] setObject:self.dockMode forKey:@"dockMode"];
  [self.input removeFromSuperview];
  if ([mode isEqualToString:@"detach"])
    {
    if (!self.entryPanel)
      {
      self.entryPanel = [[NSPanel alloc]
          initWithContentRect:NSMakeRect(0, 0, 640, h + 16)
                    styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                              NSWindowStyleMaskResizable | NSWindowStyleMaskUtilityWindow
                      backing:NSBackingStoreBuffered defer:NO];
      self.entryPanel.title = @"EZScoring Command";
      self.entryPanel.floatingPanel = YES;
      self.entryPanel.hidesOnDeactivate = NO;
      self.entryPanel.releasedWhenClosed = NO;
      self.entryPanel.delegate = self;
      if (![self.entryPanel setFrameUsingName:@"EZScoringEntry"])
        { /* first time: just below the main window */
        NSRect mf = self.window.frame;
        [self.entryPanel setFrameOrigin:NSMakePoint(mf.origin.x, MAX(0, mf.origin.y - h - 56))];
        }
      [self.entryPanel setFrameAutosaveName:@"EZScoringEntry"];
      }
    self.entryPanel.contentMinSize = NSMakeSize(320, h + 16);
    self.entryPanel.contentMaxSize = NSMakeSize(4000, h + 16);
    { /* it opens as wide as the output window, lined up with its left edge (still adjustable) */
    NSRect mf = self.window.frame;
    NSRect pf = self.entryPanel.frame;
    [self.entryPanel setContentSize:NSMakeSize(cb.size.width, h + 16)];
    pf = self.entryPanel.frame;
    [self.entryPanel setFrameOrigin:NSMakePoint(mf.origin.x, pf.origin.y)];
    }
    NSRect pb = self.entryPanel.contentView.bounds;
    self.input.frame = NSMakeRect(8, 8, pb.size.width - 16, h);
    self.input.autoresizingMask = NSViewWidthSizable;
    [self.entryPanel.contentView addSubview:self.input];
    self.scrollView.frame = cb;
    [self.entryPanel makeKeyAndOrderFront:nil];
    }
  else
    {
    [self.entryPanel orderOut:nil];
    BOOL top = [mode isEqualToString:@"top"];
    self.input.frame = NSMakeRect(8, top ? cb.size.height - h - 8 : 8, cb.size.width - 16, h);
    self.input.autoresizingMask = NSViewWidthSizable | (top ? NSViewMinYMargin : NSViewMaxYMargin);
    [content addSubview:self.input];
    self.scrollView.frame = NSMakeRect(0, top ? 0 : h + 16, cb.size.width, cb.size.height - h - 16);
    }
  if ([mode isEqualToString:@"detach"])
    self.scrollView.frame = cb;
  for (NSView *v in self.input.subviews)                /* keep the mark centred in the field */
    if ([v isKindOfClass:[NSImageView class]])
      v.frame = NSMakeRect(6, (h - 20) / 2, 20, 20);
  [self.input.window makeFirstResponder:self.input];
  (void)hadFocus;
  [self.output scrollRangeToVisible:NSMakeRange(self.output.string.length, 0)];
  }

- (void)termTop:(id)sender    { [self placeEntry:@"top"]; }
- (void)termBottom:(id)sender { [self placeEntry:@"bottom"]; }
- (void)termDetach:(id)sender { [self placeEntry:@"detach"]; }

/* the TERMinal command, run here because it is about this window; returns YES if handled */
- (BOOL)terminalCommand:(NSString *)line
  {
  NSArray *w = [[line stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceCharacterSet]]
                componentsSeparatedByCharactersInSet:[NSCharacterSet whitespaceCharacterSet]];
  NSString *cmd = [w.firstObject lowercaseString];
  if (cmd.length < 4 || ![@"terminal" hasPrefix:cmd])
    return NO;
  NSMutableArray *args = [NSMutableArray array];
  for (NSString *s in w)
    if (s.length && s != w.firstObject)
      [args addObject:s.lowercaseString];
  if (args.count == 0)
    {
    [self appendOutput:[NSString stringWithFormat:@"The command field is %@.  TERMinal TOP|BOTtom|DETach moves it.\n",
        [self.termMode isEqualToString:@"detach"] ? @"detached (a floating window)" :
        [NSString stringWithFormat:@"at the %@", self.termMode]]];
    return YES;
    }
  NSString *a = args[0];
  if (a.length >= 1 && [@"top" hasPrefix:a])
    [self placeEntry:@"top"];
  else if (a.length >= 3 && [@"bottom" hasPrefix:a])
    [self placeEntry:@"bottom"];
  else if (a.length >= 3 && [@"detach" hasPrefix:a])
    [self placeEntry:@"detach"];
  else
    [self appendOutput:@"TERMinal TOP | BOTtom | DETach\n"];
  return YES;
  }

- (void)textBigger:(id)sender  { [self setTextSize:self.fontSize + 1]; }
- (void)textSmaller:(id)sender { [self setTextSize:self.fontSize - 1]; }
- (void)textActual:(id)sender  { [self setTextSize:13.0]; }

/* File > Save as Template: asks for a name, then TEMplate -save <name>      */
/* (the setup only: no competitors or scores; the engine confirms before    */
/* it replaces an existing template)                                         */
- (void)saveTemplate:(id)sender
  {
  NSAlert *alert = [[NSAlert alloc] init];
  alert.messageText = @"Save as Template";
  alert.informativeText = @"Saves this meet's setup (events, divisions, teams, title, scoring, high score, competitor format and aliases, but no competitors or scores) as a template you can start new meets from.";
  [alert addButtonWithTitle:@"Save"];
  [alert addButtonWithTitle:@"Cancel"];
  NSTextField *name = [[NSTextField alloc] initWithFrame:NSMakeRect(0, 0, 260, 24)];
  name.placeholderString = @"template name";
  alert.accessoryView = name;
  alert.window.initialFirstResponder = name;
  [alert beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r)
    {
    NSString *t = [name.stringValue stringByTrimmingCharactersInSet:
                   [NSCharacterSet whitespaceAndNewlineCharacterSet]];
    t = [t stringByReplacingOccurrencesOfString:@"\"" withString:@""];
    if (r == NSAlertFirstButtonReturn && t.length)
      [self submitCommand:[NSString stringWithFormat:@"TEMplate -save \"%@\"", t]];
    }];
  }

- (void)updateTemplate:(id)sender
  {
  [self submitCommand:@"TEMplate -save"];
  }

/*****************************************************************************
/*  application lifecycle and window
/*****************************************************************************/

- (void)applicationWillFinishLaunching:(NSNotification *)note
  {
  [NSWindow setAllowsAutomaticWindowTabbing:NO];    /* one window; no tab items in the View menu */
  [self buildMenus];
  }

- (void)applicationDidFinishLaunching:(NSNotification *)note
  {
  self.history = [NSMutableArray array];
  { /* the last 100 commands persist between launches (~/.EZScoring/.history) */
  NSString *saved = [NSString stringWithContentsOfFile:[self historyPath]
                                              encoding:NSUTF8StringEncoding error:nil];
  for (NSString *l in [saved componentsSeparatedByString:@"\n"])
    if (l.length)
      [self.history addObject:l];
  while (self.history.count > 100)
    [self.history removeObjectAtIndex:0];
  }
  self.historyPos = (NSInteger) self.history.count;
  self.quitting = NO;
  self.workDir = [NSHomeDirectory() stringByAppendingPathComponent:@".EZScoring"];
  [[NSFileManager defaultManager] createDirectoryAtPath:self.workDir
                            withIntermediateDirectories:YES
                                             attributes:nil
                                                  error:nil];

  NSRect frame = NSMakeRect(0, 0, 900, 620);
  NSUInteger style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                     NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
  self.window = [[NSWindow alloc] initWithContentRect:frame
                                            styleMask:style
                                              backing:NSBackingStoreBuffered
                                                defer:NO];
  self.window.title = @"EZScoring";
  /* the app name is the window title, at the beginning of the title bar */
  self.window.delegate = self;

  NSView *content = self.window.contentView;

  /* command field along the top */
  /* the command field; the mark sits inside its rectangle, at the left */
  [NSTextField setCellClass:[PromptCell class]];
  self.input = [[NSTextField alloc] initWithFrame:NSMakeRect(8, frame.size.height - 34, frame.size.width - 16, 26)];
  [NSTextField setCellClass:[NSTextFieldCell class]];
  NSImageView *prompt = [self markViewWithSize:20];
  prompt.frame = NSMakeRect(6, 3, 20, 20);
  [self.input addSubview:prompt];
  self.input.font = [self mono];
  self.input.delegate = self;
  self.input.target = self;
  self.input.action = @selector(commandEntered:);
  self.input.placeholderString = @"type a command - 'help' lists them all";
  self.input.autoresizingMask = NSViewWidthSizable | NSViewMinYMargin;
  [content addSubview:self.input];

  /* scrolling output view below it */
  NSScrollView *scroll = [[NSScrollView alloc]
      initWithFrame:NSMakeRect(0, 0, frame.size.width, frame.size.height - 42)];
  scroll.hasVerticalScroller = YES;
  scroll.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;

  OutputView *ov = [[OutputView alloc] initWithFrame:scroll.bounds];
  __weak EZController *weakSelf = self;
  ov.plainClick = ^{
    EZController *me = weakSelf;
    if (me && [me.termMode isEqualToString:@"detach"])
      { /* detached: a click in the results goes on to the floating command field */
      [me.entryPanel makeKeyAndOrderFront:nil];
      [me.entryPanel makeFirstResponder:me.input];
      }
  };
  self.output = ov;
  self.output.editable = NO;
  self.output.selectable = YES;                 /* drag to select, then Command-C */
  self.output.richText = NO;
  self.output.font = [self mono];
  self.output.autoresizingMask = NSViewWidthSizable;
  self.output.textContainer.widthTracksTextView = YES;
  scroll.documentView = self.output;
  self.scrollView = scroll;
  [content addSubview:scroll];

  /* the window's position and size are remembered between launches */
  if (![self.window setFrameUsingName:@"EZScoringMain"])
    [self.window center];
  [self.window setFrameAutosaveName:@"EZScoringMain"];

  [self.window makeKeyAndOrderFront:nil];
  { /* where the command field was last time; read before anything re-places it */
  NSUserDefaults *ud = [NSUserDefaults standardUserDefaults];
  NSString *savedTerm = [ud stringForKey:@"termMode"] ?: @"top";
  self.dockMode = [[ud stringForKey:@"dockMode"] isEqualToString:@"bottom"] ? @"bottom" : @"top";
  self.termMode = savedTerm;
  if ([self mono] && self.fontSize != 13.0)
    [self setTextSize:self.fontSize];             /* the size used last time */
  [self placeEntry:savedTerm];
  }
  [self addTitleBarMarks];
  [self.window makeFirstResponder:self.input];
  [NSApp activateIgnoringOtherApps:YES];

  [self launchEngine];
  }

/* the mark in the centre of the title bar, the copyright at its far right */
- (void)addTitleBarMarks
  {
  NSView *tb = [self.window standardWindowButton:NSWindowCloseButton].superview;
  if (!tb)
    return;
  NSImageView *mark = [self markViewWithSize:22];
  mark.frame = NSMakeRect((tb.bounds.size.width - 22) / 2, (tb.bounds.size.height - 22) / 2, 22, 22);
  mark.autoresizingMask = NSViewMinXMargin | NSViewMaxXMargin | NSViewMinYMargin | NSViewMaxYMargin;
  [tb addSubview:mark];

  NSTextField *cr = [NSTextField labelWithString:@"Copyright \u00a9 1993, 2026 Tim McCoy"];
  cr.font = [NSFont systemFontOfSize:11];
  cr.textColor = [NSColor secondaryLabelColor];
  [cr sizeToFit];
  cr.frame = NSMakeRect(tb.bounds.size.width - cr.frame.size.width - 14,
                        (tb.bounds.size.height - cr.frame.size.height) / 2,
                        cr.frame.size.width, cr.frame.size.height);
  cr.autoresizingMask = NSViewMinXMargin | NSViewMinYMargin | NSViewMaxYMargin;
  [tb addSubview:cr];
  }

- (void)launchEngine
  {
  NSString *resources = [[NSBundle mainBundle] resourcePath];
  NSString *engine = [resources stringByAppendingPathComponent:@"ezscoring"];

  self.task = [[NSTask alloc] init];
  self.task.executableURL = [NSURL fileURLWithPath:engine];
  self.task.currentDirectoryURL = [NSURL fileURLWithPath:self.workDir];

  self.inPipe = [NSPipe pipe];
  NSPipe *outPipe = [NSPipe pipe];
  self.task.standardInput  = self.inPipe;
  self.task.standardOutput = outPipe;
  self.task.standardError  = outPipe;

  __weak EZController *weakSelf = self;
  outPipe.fileHandleForReading.readabilityHandler = ^(NSFileHandle *h)
    {
    NSData *d = h.availableData;
    if (d.length)
      {
      NSString *s = [[NSString alloc] initWithData:d encoding:NSUTF8StringEncoding];
      if (s)
        dispatch_async(dispatch_get_main_queue(), ^{ [weakSelf appendOutput:s]; });
      }
    };

  self.task.terminationHandler = ^(NSTask *t)
    {
    dispatch_async(dispatch_get_main_queue(), ^
      {
      EZController *me = weakSelf;
      if (!me) return;
      if (me.quitting)
        [NSApp terminate:nil];
      else
        {
        [me appendOutput:@"\n[EZScoring engine exited - close the window to quit]\n"];
        me.input.enabled = NO;
        }
      });
    };

  NSError *err = nil;
  if (![self.task launchAndReturnError:&err])
    [self appendOutput:[NSString stringWithFormat:@"Could not start the EZScoring engine: %@\n",
                        err.localizedDescription]];
  else
    [self appendOutput:[NSString stringWithFormat:@"[meet files live in %@]\n", self.workDir]];
  }

- (void)appendOutput:(NSString *)s
  {
  NSAttributedString *a = [[NSAttributedString alloc]
      initWithString:s attributes:@{ NSFontAttributeName : [self mono],
                                    NSParagraphStyleAttributeName : [self tabStyle] }];
  [self.output.textStorage appendAttributedString:a];
  [self.output scrollRangeToVisible:NSMakeRange(self.output.string.length, 0)];
  }

- (void)sendLine:(NSString *)line
  {
  if (self.task.running)
    {
    NSString *full = [line stringByAppendingString:@"\n"];
    [self.inPipe.fileHandleForWriting writeData:
        [full dataUsingEncoding:NSUTF8StringEncoding]];
    }
  }

/* echo a command into the output pane and hand it to the engine */
- (void)submitCommand:(NSString *)line
  {
  [self appendOutput:[line stringByAppendingString:@"\n"]];
  if ([self terminalCommand:line])
    return;
  if ([[line stringByTrimmingCharactersInSet:
        [NSCharacterSet whitespaceCharacterSet]].lowercaseString hasPrefix:@"quit"])
    self.quitting = YES;
  [self sendLine:line];
  }

- (void)commandEntered:(id)sender
  {
  NSString *line = self.input.stringValue;
  self.input.stringValue = @"";
  if (line.length)
    { /* the last 100 commands are remembered */
    [self.history addObject:line];
    if (self.history.count > 100)
      [self.history removeObjectAtIndex:0];
    [[self.history componentsJoinedByString:@"\n"] writeToFile:[self historyPath]
        atomically:YES encoding:NSUTF8StringEncoding error:nil];
    }
  self.historyPos = (NSInteger) self.history.count;
  [self submitCommand:line];
  }

/* put recalled text in the command field with the cursor at its end and */
/* nothing selected                                                       */
- (void)setField:(NSTextView *)tv text:(NSString *)text
  {
  tv.string = text;
  [tv setSelectedRange:NSMakeRange(text.length, 0)];
  }

/* up/down arrow history in the command field */
- (BOOL)control:(NSControl *)control
       textView:(NSTextView *)tv
    doCommandBySelector:(SEL)sel
  {
  if (sel == @selector(moveUp:))
    {
    if (self.historyPos > 0)
      {
      self.historyPos--;
      [self setField:tv text:self.history[(NSUInteger) self.historyPos]];
      }
    return YES;
    }
  if (sel == @selector(moveDown:))
    {
    if (self.historyPos < (NSInteger) self.history.count - 1)
      {
      self.historyPos++;
      [self setField:tv text:self.history[(NSUInteger) self.historyPos]];
      }
    else
      {
      self.historyPos = (NSInteger) self.history.count;
      [self setField:tv text:@""];
      }
    return YES;
    }
  return NO;
  }

/* closing the window or Cmd-Q sends 'quit' to the engine first so the */
/* save-your-changes question can be answered in the window            */
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)app
  {
  if (self.task.running && !self.quitting)
    {
    self.quitting = YES;
    [self submitCommand:@"quit"];
    return NSTerminateCancel;   /* engine exit completes the quit */
    }
  return NSTerminateNow;
  }

- (BOOL)windowShouldClose:(NSWindow *)w
  {
  if (w == self.entryPanel)
    { /* closing the floating field puts it back in the main window */
    [self placeEntry:self.dockMode];
    return NO;
    }
  [NSApp terminate:nil];
  return NO;
  }

- (void)applicationWillTerminate:(NSNotification *)note
  {
  if (self.task.running)
    [self.task terminate];
  }

@end

int main(int argc, const char *argv[])
  {
  @autoreleasepool
    {
    NSApplication *app = [NSApplication sharedApplication];
    [app setActivationPolicy:NSApplicationActivationPolicyRegular];
    EZController *c = [[EZController alloc] init];
    app.delegate = c;
    [app run];
    }
  return 0;
  }
