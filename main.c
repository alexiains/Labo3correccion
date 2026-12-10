// Informatica II - Laboratorio III
// Estudiantes: Barra, Azul - Insua, Alexia
// Repositorio GitHub: https://github.com/alexiains/Labo3correccion.git

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <sys/select.h>
#include <semaphore.h>

typedef struct {
    sem_t semaforo;
    double saldo;
} MemoriaCompartida;

MemoriaCompartida *compartida = NULL;

void credito(char *archivo_montos, int p[]);
void debito(char *archivo_montos, int p[]);