# ============================================================
#  Makefile для "Mathematics"
#    make        — собрать (цель по умолчанию)
#    make clean  — удалить build/
# ============================================================

# Компилятор (g++ из WSL — собирает Linux-бинарник)
CXX = g++

# Флаги компиляции:
#   -std=c++17 — стандарт языка
#   -Wall -Wextra — предупреждения
#   -g — отладочная инфа для gdb
#   -Isrc — заголовки ищем от src/ (чтобы работало #include "core/parser.hpp")
CXXFLAGS = -std=c++17 -Wall -Wextra -g -Isrc

# Все .cpp проекта. Новые файлы (plot2d.cpp и т.п.) дописывать сюда
SRC = src/main.cpp \
      src/core/parser.cpp \
      src/modes/calculator.cpp \
      src/modes/sequences.cpp

# Из SRC получаем пути объектников: src/X.cpp → build/X.o
OBJ = $(SRC:src/%.cpp=build/%.o)

# Итоговый бинарник
TARGET = build/math

# Линковка: $@ = цель (build/math)
$(TARGET): $(OBJ)
	$(CXX) $(OBJ) -o $@

# Компиляция одного .cpp в .o
#   $< = исходник, $@ = цель (.o)
#   $(dir $@) = папка цели, @mkdir её создаёт при необходимости
build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Удалить артефакты сборки
clean:
	rm -rf build

# "clean" — действие, а не файл
.PHONY: clean