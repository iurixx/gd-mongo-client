#!/bin/bash

# Build script for MongoDB GDExtension
# Usage: ./build.sh [setup|build|clean|rebuild]

set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
GODOT_CPP_PATH="$PROJECT_DIR/godot-cpp"
BUILD_OUTPUT="$PROJECT_DIR/bin"
EXTENSION_NAME="mongodb_extension"
LIB_PREFIX="lib"
LIB_SUFFIX=".so"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

function print_header() {
    echo -e "${BLUE}╔════════════════════════════════════════╗${NC}"
    echo -e "${BLUE}║${NC} $1"
    echo -e "${BLUE}╚════════════════════════════════════════╝${NC}"
}

function print_success() {
    echo -e "${GREEN}✅ $1${NC}"
}

function print_error() {
    echo -e "${RED}❌ $1${NC}"
}

function print_warning() {
    echo -e "${YELLOW}⚠️  $1${NC}"
}

function print_info() {
    echo -e "${BLUE}ℹ️  $1${NC}"
}

function check_deps() {
    print_header "Verificando Dependências"
    
    local deps_missing=0
    
    # Check pkg-config
    if ! command -v pkg-config &> /dev/null; then
        print_error "pkg-config não encontrado. Instale com: sudo apt install pkg-config"
        ((deps_missing++))
    else
        print_success "pkg-config encontrado"
    fi
    
    # Check g++
    if ! command -v g++ &> /dev/null; then
        print_error "g++ não encontrado. Instale com: sudo apt install build-essential"
        ((deps_missing++))
    else
        print_success "g++ encontrado"
    fi
    
    # Check scons
    if ! command -v scons &> /dev/null; then
        print_error "scons não encontrado. Instale com: sudo apt install scons"
        ((deps_missing++))
    else
        print_success "scons encontrado"
    fi
    
    # Check mongocxx
    if ! pkg-config --exists libmongocxx; then
        print_error "libmongocxx não encontrado. Instale com: sudo apt install libmongocxx-dev"
        ((deps_missing++))
    else
        print_success "libmongocxx encontrado"
    fi
    
    # Check bsoncxx
    if ! pkg-config --exists libbsoncxx; then
        print_error "libbsoncxx não encontrado. Instale com: sudo apt install libbsoncxx-dev"
        ((deps_missing++))
    else
        print_success "libbsoncxx encontrado"
    fi
    
    if [ $deps_missing -gt 0 ]; then
        print_error "Faltam $deps_missing dependência(s). Instale e tente novamente."
        exit 1
    fi
    
    print_success "Todas as dependências encontradas!"
}

function setup_godot_cpp() {
    print_header "Setup Godot CPP Bindings"
    
    if [ -d "$GODOT_CPP_PATH" ]; then
        print_warning "godot-cpp já existe em $GODOT_CPP_PATH"
        if [ -d "$GODOT_CPP_PATH/.git" ]; then
            cd "$GODOT_CPP_PATH"
            print_info "Atualizando godot-cpp para 4.6..."
            git fetch --all --tags || true
            git checkout godot-4.6-stable 2>/dev/null || git checkout 4.6 2>/dev/null || git checkout master
            git pull --ff-only || true
            cd "$PROJECT_DIR"
        else
            print_warning "O diretório godot-cpp existe, mas não é um clone Git. Preservando o conteúdo atual."
        fi
        return
    fi
    
    print_info "Clonando godot-cpp..."
    git clone https://github.com/godotengine/godot-cpp.git
    
    cd "$GODOT_CPP_PATH"
    print_info "Checking out versão 4.6..."
    git checkout godot-4.6-stable 2>/dev/null || git checkout 4.6 2>/dev/null || git checkout master
    
    print_info "Building godot-cpp (isso pode demorar)..."
    scons platform=linux target=template_release arch=x86_64
    
    cd "$PROJECT_DIR"
    print_success "godot-cpp setup completo!"
}

function build() {
    print_header "Compilando MongoDB Extension"
    
    check_deps
    
    if [ ! -d "$GODOT_CPP_PATH" ]; then
        print_warning "godot-cpp não encontrado. Executando setup..."
        setup_godot_cpp
    fi
    
    mkdir -p "$BUILD_OUTPUT"
    
    print_info "Executando scons..."
    scons platform=linux target=template_release arch=x86_64
    
    local output_file="$BUILD_OUTPUT/${LIB_PREFIX}${EXTENSION_NAME}${LIB_SUFFIX}"
    if [ -f "$output_file" ]; then
        print_success "Build completo!"
        ls -lh "$output_file"
    fi
}

function clean() {
    print_header "Limpando Arquivos de Build"
    
    print_info "Removendo bin/..."
    rm -rf "$BUILD_OUTPUT"
    
    print_info "Removendo artifacts..."
    find . -name "*.o" -delete
    find . -name "*.os" -delete
    find . -name ".sconsign.dblite" -delete
    
    print_success "Limpeza completa!"
}

function rebuild() {
    clean
    build
}

function show_help() {
    echo "MongoDB GDExtension Build Script"
    echo ""
    echo "Usage: $0 [command]"
    echo ""
    echo "Commands:"
    echo "  setup       - Download e configure godot-cpp bindings"
    echo "  build       - Compilar a extensão"
    echo "  clean       - Remover arquivos de build"
    echo "  rebuild     - Clean + build"
    echo "  check-deps  - Verificar dependências"
    echo "  help        - Mostrar esta mensagem"
    echo ""
}

# Main script logic
case "${1:-build}" in
    setup)
        setup_godot_cpp
        ;;
    build)
        build
        ;;
    clean)
        clean
        ;;
    rebuild)
        rebuild
        ;;
    check-deps)
        check_deps
        ;;
    help)
        show_help
        ;;
    *)
        print_error "Comando desconhecido: $1"
        show_help
        exit 1
        ;;
esac
