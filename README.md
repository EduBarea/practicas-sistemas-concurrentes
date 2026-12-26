# Sistemas Concurrentes y Distribuidos: prácticas

Soluciones a los problemas clásicos de sincronización y programación distribuida, implementadas en C++11 durante la asignatura *Sistemas Concurrentes y Distribuidos* (Grado en Ingeniería Informática, Universidad de Granada).

> **Autoría:** el código parte de plantillas proporcionadas por el profesorado. La sincronización, la lógica de los monitores y la comunicación entre procesos las he implementado yo. Los enunciados y la librería `scd.h` pertenecen al profesorado y no se incluyen en este repositorio.

## Contenido

| Carpeta | Tema | Herramientas |
|---|---|---|
| [`01-semaforos`](01-semaforos) | Sincronización de hebras con semáforos | C++11 `std::thread`, semáforos de `scd.h` |
| [`02-monitores`](02-monitores) | Monitores con semántica SU (Hoare) | C++11, `HoareMonitor` de `scd.h` |
| [`03-mpi`](03-mpi) | Algoritmos distribuidos con paso de mensajes | MPI (OpenMPI) |

---

## 01 · Semáforos

| Archivo | Descripción |
|---|---|
| `prod-cons-FIFO.cpp` | Productores-consumidores múltiples (4 productores, 4 consumidores, 40 ítems) con buffer circular de 10 celdas. Se usan dos semáforos para celdas libres y ocupadas, y otro para la exclusión mutua del buffer. Incluye contadores para verificar que cada dato se produce y se consume exactamente una vez. |
| `prod-cons-LIFO.cpp` | Misma solución con el buffer gestionado como pila. |
| `fumadores.cpp` | Problema de los fumadores: un estanquero y tres fumadores. Un semáforo controla el mostrador y otro por fumador indica si su ingrediente está disponible. Sin interbloqueos. |

## 02 · Monitores (semántica SU)

| Archivo | Descripción |
|---|---|
| `prodcons-mu-FIFO.cpp` | Productores-consumidores múltiples (4 productores, 5 consumidores, 40 ítems) con un monitor y buffer FIFO. |
| `prodcons-mu-LIFO.cpp` | Misma solución con buffer LIFO. |
| `fumadores-SU.cpp` | Monitor `Estanco` para los fumadores. |
| `lect-esc-SU.cpp` | Lectores-escritores con monitor, dando prioridad a los lectores. |

## 03 · MPI

| Archivo | Descripción |
|---|---|
| `prodcons2-mu.cpp` | Productores-consumidores con múltiples productores (4) y consumidores (5) y un proceso buffer. Se usan etiquetas (`etiq_productor`, `etiq_consumidor`) para implementar la **espera selectiva**: el buffer acepta solo productores si está vacío, solo consumidores si está lleno y cualquiera en otro caso. |
| `filosofos-interb.cpp` | Cena de los filósofos con procesos tenedor. Esta versión puede llegar a interbloqueo. |
| `filosofos.cpp` | Solución sin interbloqueo: el filósofo 0 pide los tenedores en orden inverso, rompiendo la simetría. |
| `filosofos-cam.cpp` | Solución con un proceso camarero que, mediante espera selectiva, impide que haya 5 filósofos sentados a la vez. |

---

## Compilación y ejecución

Requisitos: compilador con soporte de C++11, y para la parte de MPI, OpenMPI. Para las partes 01 y 02 hace falta `scd.h`, la librería del curso, que no se incluye aquí. Hay que copiarla en la misma carpeta.

**Semáforos y monitores:**

```bash
g++ -std=c++11 -pthread -o prod-cons-FIFO prod-cons-FIFO.cpp
./prod-cons-FIFO
```

**MPI** (el número de procesos debe coincidir con el esperado por cada programa):

```bash
mpicxx -std=c++11 -g -Wall -o prodcons2-mu prodcons2-mu.cpp
mpirun --oversubscribe -np 10 ./prodcons2-mu     # 4 productores + 1 buffer + 5 consumidores

mpicxx -std=c++11 -g -Wall -o filosofos filosofos.cpp
mpirun --oversubscribe -np 10 ./filosofos        # 5 filósofos + 5 tenedores

mpicxx -std=c++11 -g -Wall -o filosofos-cam filosofos-cam.cpp
mpirun --oversubscribe -np 11 ./filosofos-cam    # 5 filósofos + 5 tenedores + camarero
```

## Conceptos trabajados

- Exclusión mutua y condiciones de sincronización
- Semáforos y monitores con semántica SU (Hoare), con variables condición
- Prevención de interbloqueos e inanición
- Paso de mensajes síncrono (`MPI_Ssend`) y espera selectiva con etiquetas
- Verificación de corrección mediante contadores

## Autor

Eduardo Barea Moreno.
Perfil de LinkedIn: www.linkedin.com/in/eduardo-barea-moreno-759442457
