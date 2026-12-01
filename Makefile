# EZScore2 2.0 -- command line build for modern macOS
CC     = clang
CFLAGS = -O2 -Wno-comment -Wno-deprecated-non-prototype -Wno-format \
         -Wno-incompatible-library-redeclaration -Wno-parentheses
LDLIBS = -ledit -lsqlite3

SRCS = src/ezscore2.c src/editcmd.c src/keyword.c src/sendhelp.c \
       src/ezstat.c src/srtprnt.c src/meetdb.c src/cformat.c src/countries.c

ezscore2: $(SRCS) src/*.h src/ezscore2.ext
	$(CC) $(CFLAGS) -o ezscore2 $(SRCS) $(LDLIBS)

# assemble EZScore2.app locally, then 'make install' copies it to /Applications
# .PHONY is required: the 'app' target name collides with the app/ directory
.PHONY: app install icon clean
APP = EZScore2.app

EZScore2GUI: app/EZScore2GUI.m
	$(CC) -O2 -fobjc-arc -framework Cocoa -o EZScore2GUI app/EZScore2GUI.m

app: ezscore2 EZScore2GUI
	rm -rf $(APP)
	mkdir -p $(APP)/Contents/MacOS $(APP)/Contents/Resources
	cp app/Info.plist $(APP)/Contents/
	cp EZScore2GUI $(APP)/Contents/MacOS/EZScore2
	cp ezscore2 ezscore2.hlp $(APP)/Contents/Resources/
	cp app/EZScore2.icns app/EZScore2Mark.jpg $(APP)/Contents/Resources/
	codesign -s - --force --deep $(APP)

# regenerate app/EZScore2.icns from the drawing code in app/make_icon.m
icon:
	clang -fobjc-arc -framework Cocoa -o /tmp/make_icon app/make_icon.m
	/tmp/make_icon app/icon_1024.png
	rm -rf /tmp/EZScore2.iconset && mkdir /tmp/EZScore2.iconset
	for s in 16 32 128 256 512; do \
	  sips -z $$s $$s app/icon_1024.png --out /tmp/EZScore2.iconset/icon_$${s}x$${s}.png >/dev/null; \
	  sips -z $$((s*2)) $$((s*2)) app/icon_1024.png --out /tmp/EZScore2.iconset/icon_$${s}x$${s}@2x.png >/dev/null; \
	done
	iconutil -c icns /tmp/EZScore2.iconset -o app/EZScore2.icns

install: app
	rm -rf /Applications/$(APP)
	cp -R $(APP) /Applications/
	@echo "EZScore2 installed in /Applications."

clean:
	rm -f ezscore2
	rm -rf ezscore2.dSYM $(APP)
