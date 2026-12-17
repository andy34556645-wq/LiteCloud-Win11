BUILD_DIR ?= build

.PHONY: all server wasm android codespace clean

all: server wasm android

server:
	cmake -S server -B $(BUILD_DIR)/server -A x64 -DLITECLOUD_BUILD_ASM=ON
	cmake --build $(BUILD_DIR)/server --config Release

wasm:
	mkdir -p $(BUILD_DIR)/wasm
	emcc client/wasm/fast_yuv.c -O3 -s STANDALONE_WASM=1 -Wl,--no-entry -Wl,--export=rgba_to_yuv420 -o $(BUILD_DIR)/wasm/fast_yuv.wasm

android:
	gradle -p android :app:assembleRelease

codespace: wasm
	python3 -c "import ast, pathlib; ast.parse(pathlib.Path('server/codespace_proxy.py').read_text())"

clean:
	cmake -E rm -rf $(BUILD_DIR) android/app/build
