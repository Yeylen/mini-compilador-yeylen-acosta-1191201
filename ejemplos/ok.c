// int suma(int a, int b) {
//     int r = a + b;
//     return r;
// }

// int main() {
//     int x = 10;
//     int y = 20;

//     if (x < y) {
//         x = suma(x, y);
//     } else {
//         x = x - 1;
//     }

//     while (x > 0) {
//         x--;
//     }

//     return 0;
// }

#include <stdio.h>

int main() {
     p = 20;
    int numero = 10;
    char texto[] = "Hola";

    // ERROR SEMÁNTICO: Intentar realizar una operación aritmética 
    // entre un entero y una cadena de texto directamente.
    int resultado = numero + texto; 

    printf("%d", resultado);
    return 0;
}