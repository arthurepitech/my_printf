##
## Web playground: compiles my_printf to WebAssembly (Emscripten in Docker,
## no local install), then builds and tests the site.
##

EMSDK_IMAGE	=	emscripten/emsdk:7.0.1
WASM_FLAGS	=	-O2 -std=c11 -sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=create_printf \
				-sALLOW_MEMORY_GROWTH=1 -sDYNAMIC_EXECUTION=0 -sENVIRONMENT=web,node \
				-sFILESYSTEM=0 -sSTACK_SIZE=262144 \
				-sEXPORTED_FUNCTIONS=_playground_mine,_playground_reference,_playground_error,_malloc,_free \
				-sEXPORTED_RUNTIME_METHODS=HEAPU8 \
				-sINCOMING_MODULE_JS_API=wasmBinary

# The bonus build: the core sources with bonus/src/extension.c in place of
# src/extension.c, as bonus/Makefile builds it.
SOURCES		=	$(filter-out src/extension.c,$(patsubst ../%,%,$(wildcard ../src/*.c))) \
				bonus/src/extension.c bonus/src/my_snprintf.c web/wasm/playground.c

all: build

wasm:
	mkdir -p src/wasm
	docker run --rm -v "$(CURDIR)/..":/src -w /src $(EMSDK_IMAGE) sh -c '\
		emcc $(WASM_FLAGS) -Iinclude -Ibonus/include $(SOURCES) \
		-o web/src/wasm/my_printf.mjs'

node_modules: package.json
	npm install
	touch node_modules

build: wasm node_modules
	npm run build

test: wasm node_modules
	npm run typecheck
	npm test
	npx playwright install --with-deps chromium
	npm run build
	npm run test:e2e

.PHONY: all wasm build test
