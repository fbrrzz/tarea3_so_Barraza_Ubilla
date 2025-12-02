# Simulador de Paginación en Memoria (RAM + Swap)

Este proyecto implementa un simulador de paginación en C, que hace de forma lógica:

- Memoria física (RAM) dividida en frames.
- Memoria virtual, de tamaño aleatorio entre **1.5x y 4.5x** la memoria física.
- Memoria swap, usada cuando no caben más páginas en RAM.
- Procesos lógicos que se crean, finalizan y generan accesos a direcciones virtuales.
- Manejo de page faults y reemplazo de páginas con la política FIFO.

El objetivo es ilustrar cómo un sistema operativo podría administrar memoria paginada y simular el comportamiento de la RAM/swap ante distintos patrones de uso.

---

## 1. Requerimientos del enunciado (checklist)

Este simulador cumple con los siguientes puntos solicitados:

1. **Entrada de parámetros de memoria**
   - Se ingresa por teclado:
     - Tamaño de la memoria física (MB).
     - Tamaño de cada página (KB).
   - La memoria virtual se define como un valor aleatorio entre `1.5x` y `4.5x` la memoria física.

2. **Creación de procesos lógicos cada 2 segundos**
   - Cada 2 segundos se crea un proceso nuevo.
   - El tamaño del proceso se elige aleatoriamente dentro de un rango [min_MB, max_MB], entregado como parámetros por línea de comandos.
   - Cada proceso se divide en páginas; sus páginas se cargan en:
     - RAM (si hay frames disponibles), o
     - swap (si no queda RAM libre).
   - Si no queda espacio ni en RAM ni en swap, la simulación se detiene.

3. **Eventos periódicos desde los 30 segundos**
   A partir de los 30 segundos de ejecución, cada 5 segundos:
   - Se finaliza un proceso aleatorio, liberando sus páginas en RAM y en swap.
   - Se simula el acceso a una dirección virtual aleatoria de un proceso vivo:
     - Si la página está en RAM  -> HIT.
     - Si no está en RAM → PAGE FAULT, se simula swap-in usando una política de reemplazo de páginas (FIFO).

4. **Fin de la simulación por falta de memoria**
   - Si al crear procesos o al manejar un page fault no existe memoria disponible ni en RAM ni en swap para alojar páginas,
     el programa muestra un mensaje y termina la simulación.

---

## 2. Política de reemplazo de páginas

La política de reemplazo usada es **FIFO (First In, First Out)**.

- Cada frame de RAM guarda un campo `load_time`, que representa el tiempo lógico (en segundos) en el que se cargó la página.
- Cuando ocurre un page fault y no hay frames libres:
  1. Se recorre el arreglo de frames.
  2. Se elige como víctima el frame cuya página fue cargada hace más tiempo (es decir, el que tiene menor `load_time`).
  3. La página víctima se mueve a swap.
  4. El frame liberado se usa para cargar la nueva página que causó el page fault.

Esto modela la idea de FIFO:  
> *“La página que entró primero es la primera en salir cuando se necesita espacio.”*

Durante la ejecución, el programa muestra por pantalla:

- Cuándo ocurre un PAGE FAULT.
- Qué página es elegida como víctima.
- A qué slot de swap se manda la página reemplazada.
- En qué frame se carga la nueva página.

---

## 3. Compilación

Requisitos:

- Sistema tipo UNIX (Linux, macOS, WSL, etc.).
- Compilador C (por ejemplo `gcc`).

Para compilar:

cd rutaarchivo/

gcc simulador_paginacion.c -o simulador_paginacion -lm

./simulador_paginacion [min_rango_tamaño_procesos] [max_rango_tamaño_procesos]

--
## Ejemplo: 

./simulador_paginación 1 2 

Teniendo esto: Rango de tamaño de procesos: [1.00 MB, 2.00 MB]
