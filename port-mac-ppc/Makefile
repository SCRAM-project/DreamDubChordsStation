BUNDLE = Dream Dub Chords Station.vst
MACOS_DIR = $(BUNDLE)/Contents/MacOS
RES_DIR = $(BUNDLE)/Contents/Resources

all:
	mkdir -p "$(MACOS_DIR)" "$(RES_DIR)"
	printf 'BNDL????' > "$(BUNDLE)/Contents/PkgInfo"
	printf '<?xml version="1.0" encoding="UTF-8"?>\n<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://apple.com">\n<plist version="1.0"><dict>\n<key>CFBundleExecutable</key><string>Dream Dub Chords Station</string>\n<key>CFBundleIdentifier</key><string>com.scramproject.dreamdubchordsstation</string>\n<key>CFBundleName</key><string>Dream Dub Chords Station</string>\n<key>CFBundlePackageType</key><string>BNDL</string>\n<key>CFBundleSignature</key><string>Ddcs</string>\n<key>CFBundleVersion</key><string>11.0.0</string>\n</dict></plist>\n' > "$(BUNDLE)/Contents/Info.plist"
	g++ -O3 -mcpu=G4 -ffast-math -bundle -fvisibility=hidden -mmacosx-version-min=10.4 -framework Carbon -framework ApplicationServices DubPpcPlugin.cpp -o "$(MACOS_DIR)/Dream Dub Chords Station"
	file "$(MACOS_DIR)/Dream Dub Chords Station"

install: all
	mkdir -p ~/Library/Audio/Plug-Ins/VST
	rm -rf ~/Library/Audio/Plug-Ins/VST/"$(BUNDLE)"
	cp -R "$(BUNDLE)" ~/Library/Audio/Plug-Ins/VST/
	@echo "INSTALLED TO ~/Library/Audio/Plug-Ins/VST/$(BUNDLE)"
