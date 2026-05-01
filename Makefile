# Makefile para MongoDB GDExtension
# Uso: make [build|clean|rebuild|help]

.PHONY: help build clean rebuild setup

SCONS_ARGS = platform=linux target=template_release arch=x86_64

help:
	@echo "MongoDB GDExtension Makefile"
	@echo ""
	@echo "Targets:"
	@echo "  make setup     - Download godot-cpp bindings"
	@echo "  make build     - Compile the extension"
	@echo "  make clean     - Remove build artifacts"
	@echo "  make rebuild   - Clean and rebuild"
	@echo "  make check-deps - Check if dependencies are installed"

setup:
	@echo "📥 Cloning godot-cpp..."
	@if [ ! -d "godot-cpp" ]; then \
		git clone https://github.com/godotengine/godot-cpp.git; \
		cd godot-cpp && git checkout 4.0 && cd ..; \
	fi
	@echo "✅ Setup complete"

check-deps:
	@echo "🔍 Checking dependencies..."
	@which pkg-config > /dev/null || (echo "❌ pkg-config not found" && exit 1)
	@which g++ > /dev/null || (echo "❌ g++ not found" && exit 1)
	@which scons > /dev/null || (echo "❌ scons not found" && exit 1)
	@pkg-config --exists libmongocxx || (echo "❌ libmongocxx not found" && exit 1)
	@pkg-config --exists libbsoncxx || (echo "❌ libbsoncxx not found" && exit 1)
	@echo "✅ All dependencies found!"

build: check-deps
	@echo "🔨 Building mongodb_extension..."
	@scons $(SCONS_ARGS)
	@echo "✅ Build complete! Output: bin/mongodb_extension.so"
	@ls -lh bin/mongodb_extension.so

clean:
	@echo "🧹 Cleaning build artifacts..."
	@rm -rf bin/mongodb_extension.so
	@rm -rf .sconsign.dblite
	@find . -name "*.o" -delete
	@find . -name "*.os" -delete
	@echo "✅ Clean complete"

rebuild: clean build
	@echo "✅ Rebuild complete"

# Instalar para desenvolvimento
install-dev: build
	@echo "📦 Installing for development..."
	@mkdir -p ~/.godot/extensions/mongodb_extension/bin
	@cp bin/mongodb_extension.so ~/.godot/extensions/mongodb_extension/bin/
	@cp mongodb_extension.gdextension ~/.godot/extensions/mongodb_extension/
	@echo "✅ Installed to ~/.godot/extensions/mongodb_extension"

.DEFAULT_GOAL := help
