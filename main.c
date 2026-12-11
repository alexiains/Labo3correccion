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

int main(void) {
    int pipe_credito[2];
    int pipe_debito[2];

    // Crear región de memoria compartida antes de crear los hijos
    compartida = mmap(NULL, sizeof(MemoriaCompartida),
                      PROT_READ | PROT_WRITE,
                      MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (compartida == MAP_FAILED) {
        perror("Error al crear memoria compartida");
        exit(EXIT_FAILURE);
    }

    compartida->saldo = 0.0;

    // pshared = 1 permite compartir el semáforo entre procesos distintos
    if (sem_init(&compartida->semaforo, 1, 1) == -1) {
        perror("Error al inicializar el semáforo");
        exit(EXIT_FAILURE);
    }

    // Crear pipes para comunicación hijo -> padre
    if (pipe(pipe_credito) == -1 || pipe(pipe_debito) == -1) {
        perror("Error al crear los pipes");
        exit(EXIT_FAILURE);
    }

    // Crear proceso hijo crédito
    pid_t pid_cred = fork();
    if (pid_cred == -1) {
        perror("Error en fork() para Crédito");
        exit(EXIT_FAILURE);
    }
    if (pid_cred == 0) {
        close(pipe_debito[0]);
        close(pipe_debito[1]);
        close(pipe_credito[0]);
        credito("credito.txt", pipe_credito);
    }

    // Crear proceso hijo débito
    pid_t pid_deb = fork();
    if (pid_deb == -1) {
        perror("Error en fork() para Débito");
        exit(EXIT_FAILURE);
    }
    if (pid_deb == 0) {
        close(pipe_credito[0]);
        close(pipe_credito[1]);
        close(pipe_debito[0]);
        debito("debito.txt", pipe_debito);
    }

    // Proceso Padre: cierra extremos de escritura
    close(pipe_credito[1]);
    close(pipe_debito[1]);

    int cred_activo = 1;
    int deb_activo = 1;
    double monto = 0.0;

    while (cred_activo || deb_activo) {
        fd_set lectura;
        FD_ZERO(&lectura);
        int max_fd = -1;

        if (cred_activo) {
            FD_SET(pipe_credito[0], &lectura);
            if (pipe_credito[0] > max_fd) {
                max_fd = pipe_credito[0];
            }
        }
        if (deb_activo) {
            FD_SET(pipe_debito[0], &lectura);
            if (pipe_debito[0] > max_fd) {
                max_fd = pipe_debito[0];
            }
        }

        if (select(max_fd + 1, &lectura, NULL, NULL, NULL) == -1) {
            perror("Error en select()");
            break;
        }

        if (cred_activo && FD_ISSET(pipe_credito[0], &lectura)) {
            ssize_t leidos = read(pipe_credito[0], &monto, sizeof(double));
            if (leidos > 0) {
                printf("[Padre] Crédito recibido: +$%.2f\n", monto);
            } else {
                close(pipe_credito[0]);
                cred_activo = 0;
            }
        }

        if (deb_activo && FD_ISSET(pipe_debito[0], &lectura)) {
            ssize_t leidos = read(pipe_debito[0], &monto, sizeof(double));
            if (leidos > 0) {
                printf("[Padre] Débito recibido:  -$%.2f\n", monto);
            } else {
                close(pipe_debito[0]);
                deb_activo = 0;
            }
        }
    }

    waitpid(pid_cred, NULL, 0);
    waitpid(pid_deb, NULL, 0);

    printf("\n----------------------------------------\n");
    printf("[Padre] Saldo final: $%.2f\n", compartida->saldo);
    printf("----------------------------------------\n");

    sem_destroy(&compartida->semaforo);
    munmap(compartida, sizeof(MemoriaCompartida));

    return 0;
}

void credito(char *archivo_montos, int p[]) {
    FILE *fp = fopen(archivo_montos, "r");
    if (fp == NULL) {
        perror("Error al abrir archivo de crédito");
        close(p[1]);
        exit(EXIT_FAILURE);
    }

    double monto = 0.0;
    while (fscanf(fp, "%lf", &monto) == 1) {
        sem_wait(&compartida->semaforo);
        compartida->saldo += monto;
        sem_post(&compartida->semaforo);

        write(p[1], &monto, sizeof(double));
    }

    fclose(fp);
    close(p[1]);
    exit(EXIT_SUCCESS);
}

void debito(char *archivo_montos, int p[]) {
    FILE *fp = fopen(archivo_montos, "r");
    if (fp == NULL) {
        perror("Error al abrir archivo de débito");
        close(p[1]);
        exit(EXIT_FAILURE);
    }

    double monto = 0.0;
    while (fscanf(fp, "%lf", &monto) == 1) {
        sem_wait(&compartida->semaforo);
        compartida->saldo -= monto;
        sem_post(&compartida->semaforo);

        write(p[1], &monto, sizeof(double));
    }

    fclose(fp);
    close(p[1]);
    exit(EXIT_SUCCESS);
}