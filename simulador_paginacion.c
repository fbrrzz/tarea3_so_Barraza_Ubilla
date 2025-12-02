#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <math.h>

#define MAX_PROCESSES 256

typedef struct {
    int frame_id;
    int pid;          
    int page_number;  
    int occupied;     
    long long load_time; 
} Frame;

typedef struct {
    int slot_id;
    int pid;
    int page_number;
    int occupied; 
} SwapSlot;

typedef struct {
    int pid;
    long long size_bytes;
    int num_pages;
    int *page_in_ram;   
    int *page_in_swap;  
    int alive;
} Process;



Frame *frames = NULL;
SwapSlot *swap_slots = NULL;
Process processes[MAX_PROCESSES];

int num_frames = 0;
int num_swap_slots = 0;

long long phys_mem_bytes = 0;
long long virt_mem_bytes = 0;
long long swap_bytes = 0;
long long page_size_bytes = 0;

long long global_time = 0; 
int current_pid = 1;
int total_processes_alive = 0;


double g_min_proc_mb = 1.0;
double g_max_proc_mb = 4.0;




int random_int(int a, int b) {
    if (b < a) return a;
    return a + rand() % (b - a + 1);
}

int find_free_frame() {
    for (int i = 0; i < num_frames; i++) {
        if (!frames[i].occupied) return i;
    }
    return -1;
}

int find_free_swap_slot() {
    for (int i = 0; i < num_swap_slots; i++) {
        if (!swap_slots[i].occupied) return i;
    }
    return -1;
}


int choose_victim_frame_fifo() {
    int victim = -1;
    long long best_time = 0;

    for (int i = 0; i < num_frames; i++) {
        if (frames[i].occupied) {
            if (victim == -1 || frames[i].load_time < best_time) {
                victim = i;
                best_time = frames[i].load_time;
            }
        }
    }
    return victim;
}


Process* create_process() {
    if (total_processes_alive >= MAX_PROCESSES) {
        printf("Máximo de procesos lógicos alcanzado, no se crean más.\n");
        return NULL;
    }

    
    int idx = -1;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (!processes[i].alive) {
            idx = i;
            break;
        }
    }
    if (idx == -1) {
        printf("No hay espacio libre para procesos.\n");
        return NULL;
    }

    
    int min_mb_i = (int)ceil(g_min_proc_mb);
    int max_mb_i = (int)floor(g_max_proc_mb);
    if (max_mb_i < min_mb_i) {
        max_mb_i = min_mb_i;
    }
    int size_mb = random_int(min_mb_i, max_mb_i);
    long long size_bytes = (long long)size_mb * 1024LL * 1024LL;

    Process *p = &processes[idx];
    p->pid = current_pid++;
    p->size_bytes = size_bytes;
    p->num_pages = (int)ceil((double)p->size_bytes / (double)page_size_bytes);
    p->alive = 1;
    total_processes_alive++;

    p->page_in_ram  = (int*)malloc(sizeof(int) * p->num_pages);
    p->page_in_swap = (int*)malloc(sizeof(int) * p->num_pages);
    if (!p->page_in_ram || !p->page_in_swap) {
        perror("malloc");
        exit(1);
    }
    for (int i = 0; i < p->num_pages; i++) {
        p->page_in_ram[i] = -1;
        p->page_in_swap[i] = -1;
    }

    printf("\n Creando proceso PID=%d, tamaño=%lld bytes (~%d MB), páginas=%d\n",
           p->pid, p->size_bytes, size_mb, p->num_pages);

    
    for (int page = 0; page < p->num_pages; page++) {
        int f = find_free_frame();
        if (f != -1) {
            
            frames[f].occupied = 1;
            frames[f].pid = p->pid;
            frames[f].page_number = page;
            frames[f].load_time = global_time;
            p->page_in_ram[page] = f;
            printf("    - Página %d del PID=%d cargada en frame %d (RAM)\n",
                   page, p->pid, f);
        } else {
            
            int s = find_free_swap_slot();
            if (s == -1) {
                printf("\n No hay memoria disponible ni en RAM ni en swap "
                       "al crear proceso. Fin de simulación.\n");
                exit(0); 
            }
            swap_slots[s].occupied = 1;
            swap_slots[s].pid = p->pid;
            swap_slots[s].page_number = page;
            p->page_in_swap[page] = s;
            printf("    - Página %d del PID=%d almacenada en espacio de la swap %d\n",
                   page, p->pid, s);
        }
    }

    return p;
}


void free_process(Process *p) {
    if (!p || !p->alive) return;

    printf("\n Finalizando proceso PID=%d, liberando sus páginas\n", p->pid);

    for (int page = 0; page < p->num_pages; page++) {
        int f = p->page_in_ram[page];
        if (f != -1) {
            frames[f].occupied = 0;
            frames[f].pid = -1;
            frames[f].page_number = -1;
            frames[f].load_time = 0;
        }

        int s = p->page_in_swap[page];
        if (s != -1) {
            swap_slots[s].occupied = 0;
            swap_slots[s].pid = -1;
            swap_slots[s].page_number = -1;
        }
    }

    free(p->page_in_ram);
    free(p->page_in_swap);
    p->alive = 0;
    total_processes_alive--;
}


Process* get_random_alive_process() {
    if (total_processes_alive == 0) return NULL;

    int intentos = 0;
    while (intentos < 1000) {
        int idx = rand() % MAX_PROCESSES;
        if (processes[idx].alive) {
            return &processes[idx];
        }
        intentos++;
    }
    return NULL;
}


void simulate_random_access() {
    if (total_processes_alive == 0) {
        printf("No hay procesos vivos para simular acceso de memoria.\n");
        return;
    }

    Process *p = get_random_alive_process();
    if (!p) return;

    
    int page = rand() % p->num_pages;
    long long offset = random_int(0, (int)page_size_bytes - 1);
    long long vaddr = (long long)page * page_size_bytes + offset;

    printf("\nAcceso a dirección virtual aleatoria:\n");
    printf("    PID=%d, página=%d, offset=%lld, vaddr=%lld\n",
           p->pid, page, offset, vaddr);

    
    if (p->page_in_ram[page] != -1) {
        int frame_id = p->page_in_ram[page];
        printf("    -> HIT: página está en RAM (frame %d)\n", frame_id);
        return;
    }

    
    printf("    -> PAGE FAULT en página %d del PID=%d\n", page, p->pid);

    
    int f = find_free_frame();
    if (f == -1) {
        
        int victim = choose_victim_frame_fifo();
        if (victim == -1) {
            printf("\nNo hay frame disponible para reemplazo. "
                   "Fin de simulación.\n");
            exit(0);
        }

        printf("    -> Reemplazo FIFO: frame seleccionado=%d (PID=%d, página=%d)\n",
               victim, frames[victim].pid, frames[victim].page_number);

        
        int s = find_free_swap_slot();
        if (s == -1) {
            printf("\n No hay espacio libre en swap para escribir el seleccionado. "
                   "Fin de simulación.\n");
            exit(0); 
        }

        int vpid = frames[victim].pid;
        int vpage = frames[victim].page_number;

        swap_slots[s].occupied = 1;
        swap_slots[s].pid = vpid;
        swap_slots[s].page_number = vpage;

        
        Process *victim_proc = NULL;
        for (int i = 0; i < MAX_PROCESSES; i++) {
            if (processes[i].alive && processes[i].pid == vpid) {
                victim_proc = &processes[i];
                break;
            }
        }
        if (victim_proc) {
            victim_proc->page_in_ram[vpage] = -1;
            victim_proc->page_in_swap[vpage] = s;
        }

        printf("    -> Página seleccionada (PID=%d, pág=%d) movida a espacio en la swap %d\n",
               vpid, vpage, s);

        
        f = victim;
    }

    
    int old_swap = p->page_in_swap[page];
    if (old_swap != -1) {
        swap_slots[old_swap].occupied = 0;
        swap_slots[old_swap].pid = -1;
        swap_slots[old_swap].page_number = -1;
    }

    frames[f].occupied = 1;
    frames[f].pid = p->pid;
    frames[f].page_number = page;
    frames[f].load_time = global_time;

    p->page_in_ram[page] = f;
    p->page_in_swap[page] = -1;

    printf("    -> Página %d del PID=%d cargada en frame %d tras page fault\n",
           page, p->pid, f);
}


void terminate_random_process() {
    if (total_processes_alive == 0) {
        printf("No hay procesos vivos para terminar.\n");
        return;
    }
    Process *p = get_random_alive_process();
    if (!p) return;

    free_process(p);
}



int main(int argc, char *argv[]) {
    srand(time(NULL));

    
    if (argc < 3) {
        printf("Uso: %s <tam_min_proceso_MB> <tam_max_proceso_MB>\n", argv[0]);
        printf("Ejemplo: %s 1 4\n", argv[0]);
        return 1;
    }

    g_min_proc_mb = atof(argv[1]);
    g_max_proc_mb = atof(argv[2]);

    if (g_min_proc_mb <= 0 || g_max_proc_mb <= 0 || g_max_proc_mb < g_min_proc_mb) {
        printf("Rango de tamaños de proceso inválido.\n");
        return 1;
    }

    
    double phys_mem_mb;
    double page_size_kb;

    printf("Ingrese tamaño de la memoria física (en MB): ");
    if (scanf("%lf", &phys_mem_mb) != 1) {
        printf("Error leyendo memoria física.\n");
        return 1;
    }

    printf("Ingrese tamaño de cada página (en KB): ");
    if (scanf("%lf", &page_size_kb) != 1) {
        printf("Error leyendo tamaño de página.\n");
        return 1;
    }

    phys_mem_bytes = (long long)(phys_mem_mb * 1024.0 * 1024.0);
    page_size_bytes = (long long)(page_size_kb * 1024.0);

    if (phys_mem_bytes <= 0 || page_size_bytes <= 0) {
        printf("Valores inválidos de memoria o página.\n");
        return 1;
    }

    num_frames = (int)(phys_mem_bytes / page_size_bytes);
    if (num_frames <= 0) {
        printf("La memoria física es demasiado pequeña para al menos un frame.\n");
        return 1;
    }

    
    double factor = (double)random_int(15, 45) / 10.0; 
    virt_mem_bytes = (long long)(phys_mem_bytes * factor);

    
    swap_bytes = virt_mem_bytes - phys_mem_bytes;
    if (swap_bytes < page_size_bytes) {
        
        swap_bytes = page_size_bytes;
    }
    num_swap_slots = (int)(swap_bytes / page_size_bytes);
    if (num_swap_slots <= 0) num_swap_slots = 1;

    printf("\n--- Parámetros de la simulación ---\n");
    printf("Política de reemplazo de páginas: FIFO\n");
    printf("Memoria física: %lld bytes (%.2f MB), frames=%d\n",
           phys_mem_bytes, phys_mem_mb, num_frames);
    printf("Tamaño de página: %lld bytes (%.2f KB)\n",
           page_size_bytes, page_size_kb);
    printf("Memoria virtual: %lld bytes (factor aleatorio %.2f)\n",
           virt_mem_bytes, factor);
    printf("Memoria swap: %lld bytes, espacios en swap=%d\n",
           swap_bytes, num_swap_slots);
    printf("Rango de tamaño de procesos: [%.2f MB, %.2f MB]\n",
           g_min_proc_mb, g_max_proc_mb);

    
    frames = (Frame*)malloc(sizeof(Frame) * num_frames);
    swap_slots = (SwapSlot*)malloc(sizeof(SwapSlot) * num_swap_slots);
    if (!frames || !swap_slots) {
        perror("malloc");
        return 1;
    }

    for (int i = 0; i < num_frames; i++) {
        frames[i].frame_id = i;
        frames[i].occupied = 0;
        frames[i].pid = -1;
        frames[i].page_number = -1;
        frames[i].load_time = 0;
    }
    for (int i = 0; i < num_swap_slots; i++) {
        swap_slots[i].slot_id = i;
        swap_slots[i].occupied = 0;
        swap_slots[i].pid = -1;
        swap_slots[i].page_number = -1;
    }
    for (int i = 0; i < MAX_PROCESSES; i++) {
        processes[i].alive = 0;
    }

    printf("\nIniciando simulación...\n");

    long long seconds = 0;

    while (1) {
        sleep(1);
        seconds++;
        global_time = seconds;

        
        if (seconds % 2 == 0) {
            create_process();
        }

        
        if (seconds >= 30 && seconds % 5 == 0) {
            terminate_random_process();
            simulate_random_access();
        }

        
    }

    
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (processes[i].alive) {
            free_process(&processes[i]);
        }
    }
    free(frames);
    free(swap_slots);

    return 0;
}
