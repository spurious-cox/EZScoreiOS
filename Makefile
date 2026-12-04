# EZScoring 2.0 -- command line build for modern macOS
CC     = clang
CFLAGS = -O2 -Wno-comment -Wno-deprecated-non-prototype -Wno-format \
         -Wno-incompatible-library-redeclaration -Wno-parentheses
LDLIBS = -ledit -lsqlite3

SRCS = src/ezscoring.c src/editcmd.c src/keyword.c src/sendhelp.c \
       src/ezstat.c src/srtprnt.c src/meetdb.c src/cformat.c src/countries.c src/avery.c

ezscoring: $(SRCS) src/*.h src/ezscoring.ext
	$(CC) $(CFLAGS) -o ezscoring $(SRCS) $(LDLIBS)

# assemble EZScoring.app locally, then 'make install' copies it to /Applications
# .PHONY is required: the 'app' target name collides with the mac/ directory
.PHONY: app install icon clean
APP = EZScoring.app

EZScoringGUI: mac/EZScoringGUI.m
	$(CC) -O2 -fobjc-arc -framework Cocoa -o EZScoringGUI mac/EZScoringGUI.m

app: ezscoring EZScoringGUI
	rm -rf $(APP)
	mkdir -p $(APP)/Contents/MacOS $(APP)/Contents/Resources
	cp mac/Info.plist $(APP)/Contents/
	cp EZScoringGUI $(APP)/Contents/MacOS/EZScoring
	cp ezscoring ezscoring.hlp $(APP)/Contents/Resources/
	cp mac/EZScoring.icns mac/EZScoringMark.jpg $(APP)/Contents/Resources/
	codesign -s - --force --deep $(APP)

# regenerate mac/EZScoring.icns from the drawing code in mac/make_icon.m
icon:
	clang -fobjc-arc -framework Cocoa -o /tmp/make_icon mac/make_icon.m
	/tmp/make_icon mac/icon_1024.png
	rm -rf /tmp/EZScoring.iconset && mkdir /tmp/EZScoring.iconset
	for s in 16 32 128 256 512; do \
	  sips -z $$s $$s mac/icon_1024.png --out /tmp/EZScoring.iconset/icon_$${s}x$${s}.png >/dev/null; \
	  sips -z $$((s*2)) $$((s*2)) mac/icon_1024.png --out /tmp/EZScoring.iconset/icon_$${s}x$${s}@2x.png >/dev/null; \
	done
	iconutil -c icns /tmp/EZScoring.iconset -o mac/EZScoring.icns

install: app
	rm -rf /Applications/$(APP)
	cp -R $(APP) /Applications/
	@echo "EZScoring installed in /Applications."

clean:
	rm -f ezscoring
	rm -rf ezscoring.dSYM $(APP)
