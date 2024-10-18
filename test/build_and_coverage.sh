#!/bin/bash

# Eliminar el directorio build si existe
rm -rf build

# Crear el directorio build y cambiar a él
mkdir build && cd build

# Ejecutar cmake con la opción de cobertura activada
cmake -DRUN_COVERAGE=ON ..

# Compilar el proyecto
make

# Ejecutar las pruebas
ctest

# Reiniciar los contadores de cobertura antes de ejecutar los tests
lcov --zerocounters --directory .

# Ejecutar los tests (asumiendo que tienes un ejecutable de tests)
./test_test  # Ajusta esto al nombre real de tu ejecutable de tests

# Capturar la información de cobertura
lcov --capture --directory . --output-file coverage.info

# Filtrar la información de cobertura
lcov --remove coverage.info '/external/*' '/build/*' '/usr/*' '*/test/*' ${LCOV_REMOVE_EXTRA} --output-file coverage_filtered.info

# Asegurarse de que solo se incluyan los archivos fuente de tu proyecto
lcov --extract coverage_filtered.info '*/src/*' --output-file coverage_final.info

# Generar el informe HTML con más detalles
genhtml coverage_final.info --output-directory coverage_report --legend --title "Coverage Report" --num-spaces 4

# Abrir el informe en Firefox
firefox coverage_report/index.html
