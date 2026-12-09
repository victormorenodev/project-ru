.DEFAULT_GOAL := ru

CXX ?= g++
CPPFLAGS += -Iinclude
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Wpedantic -pthread
LDLIBS += -pthread
QT_FLAGS = $(shell pkg-config --cflags Qt6Widgets)
QT_LIBS = $(shell pkg-config --libs Qt6Widgets)

# Cada frente acrescenta seus .cpp no diretório do módulo.
objetos = $(patsubst %.cpp,build/%.o,$(wildcard $(1)/*.cpp))
MOTOR := $(call objetos,src/motor)
CENA := $(call objetos,src/cena)
UI := $(filter-out build/src/ui/main.o,$(call objetos,src/ui))
MAIN := build/src/ui/main.o
TMOTOR := $(call objetos,tests/motor)
TCENA := $(call objetos,tests/cena)
TUI := $(filter-out build/tests/ui/simuladores.o,$(call objetos,tests/ui))
SIM := build/tests/ui/simuladores.o
INTEGRACAO := $(call objetos,tests/integracao)

.PHONY: ru run ui-demo teste teste-motor teste-cena teste-ui teste-integracao
ru: build/ru
run: build/ru
	./build/ru
ui-demo: build/ui-demo
	./build/ui-demo

teste: teste-motor teste-cena teste-ui teste-integracao
teste-motor: build/teste-motor
	./$<
teste-cena: build/teste-cena
	./$<
teste-ui: build/teste-ui
	QT_QPA_PLATFORM=offscreen QT_QPA_PLATFORMTHEME=generic QT_STYLE_OVERRIDE=Fusion ./$<
teste-integracao: build/teste-integracao
	./$<

build/ru: $(MAIN) $(UI) $(MOTOR) $(CENA)
build/ui-demo: $(MAIN) $(UI) $(SIM)
build/teste-ui: $(TUI) $(UI) $(SIM)
build/teste-motor: $(TMOTOR) $(MOTOR)
build/teste-cena: $(TCENA) $(CENA)
build/teste-integracao: $(INTEGRACAO) $(MOTOR) $(CENA)

build/ru build/ui-demo build/teste-ui: private LDLIBS += $(QT_LIBS)
build/ru build/ui-demo build/teste-ui build/teste-motor build/teste-cena build/teste-integracao:
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(UI) $(MAIN) $(TUI): private CPPFLAGS += $(QT_FLAGS) -fPIC -Isrc/ui
build/%.o: %.cpp Makefile
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

-include $(wildcard build/src/*/*.d build/tests/*/*.d)
