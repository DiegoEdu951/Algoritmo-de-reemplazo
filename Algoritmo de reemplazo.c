#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <sys/time.h>
#endif

typedef struct {
    char nombre[30];
    int fallosPagina;
    int aciertosPagina;
    int llamadasSistema;
    int interrupciones;
    long long tiempoEjecucion;
} Metricas;

long long obtenerTiempoActual() {
    #ifdef _WIN32
        FILETIME ft;
        GetSystemTimeAsFileTime(&ft);
        return (long long)ft.dwLowDateTime + ((long long)ft.dwHighDateTime << 32);
    #else
        struct timeval tv;
        gettimeofday(&tv, NULL);
        return tv.tv_sec * 1000000LL + tv.tv_usec;
    #endif
}

// FIFO
Metricas fifo(int marcos, int* refs, int n) {
    Metricas m = {"FIFO", 0, 0, 0, 0, 0};
    int memoria[10], cola[10], frente = 0, fin = 0, count = 0;
    
    for(int i = 0; i < marcos; i++) memoria[i] = -1;
    
    long long inicio = obtenerTiempoActual();
    
    for(int i = 0; i < n; i++) {
        m.interrupciones++;
        int encontrada = 0;
        for(int j = 0; j < count; j++) 
            if(memoria[j] == refs[i]) { encontrada = 1; break; }
        
        if(encontrada) m.aciertosPagina++;
        else {
            m.fallosPagina++;
            m.llamadasSistema++;
            if(count < marcos) {
                memoria[count] = refs[i];
                cola[fin] = refs[i];
                fin = (fin + 1) % marcos;
                count++;
            } else {
                int eliminar = cola[frente];
                for(int j = 0; j < count; j++) 
                    if(memoria[j] == eliminar) { memoria[j] = refs[i]; break; }
                cola[frente] = refs[i];
                frente = (frente + 1) % marcos;
            }
        }
    }
    
    m.tiempoEjecucion = obtenerTiempoActual() - inicio;
    return m;
}

// LRU
Metricas lru(int marcos, int* refs, int n) {
    Metricas m = {"LRU", 0, 0, 0, 0, 0};
    int memoria[10][2]; // [id, tiempo]
    for(int i = 0; i < marcos; i++) memoria[i][0] = -1;
    
    int tiempo = 0, count = 0;
    long long inicio = obtenerTiempoActual();
    
    for(int i = 0; i < n; i++) {
        m.interrupciones++;
        tiempo++;
        int encontrada = -1;
        for(int j = 0; j < count; j++) 
            if(memoria[j][0] == refs[i]) { encontrada = j; break; }
        
        if(encontrada != -1) {
            m.aciertosPagina++;
            memoria[encontrada][1] = tiempo;
        } else {
            m.fallosPagina++;
            m.llamadasSistema++;
            if(count < marcos) {
                memoria[count][0] = refs[i];
                memoria[count][1] = tiempo;
                count++;
            } else {
                int minT = tiempo, idx = 0;
                for(int j = 0; j < count; j++) 
                    if(memoria[j][1] < minT) { minT = memoria[j][1]; idx = j; }
                memoria[idx][0] = refs[i];
                memoria[idx][1] = tiempo;
            }
        }
    }
    
    m.tiempoEjecucion = obtenerTiempoActual() - inicio;
    return m;
}

// Reloj
Metricas reloj(int marcos, int* refs, int n) {
    Metricas m = {"Reloj", 0, 0, 0, 0, 0};
    int memoria[10][2]; // [id, bitR]
    for(int i = 0; i < marcos; i++) memoria[i][0] = -1;
    
    int puntero = 0, count = 0;
    long long inicio = obtenerTiempoActual();
    
    for(int i = 0; i < n; i++) {
        m.interrupciones++;
        int encontrada = -1;
        for(int j = 0; j < count; j++) 
            if(memoria[j][0] == refs[i]) { encontrada = j; break; }
        
        if(encontrada != -1) {
            m.aciertosPagina++;
            memoria[encontrada][1] = 1;
        } else {
            m.fallosPagina++;
            m.llamadasSistema++;
            if(count < marcos) {
                memoria[count][0] = refs[i];
                memoria[count][1] = 1;
                count++;
            } else {
                while(1) {
                    if(memoria[puntero][1] == 0) {
                        memoria[puntero][0] = refs[i];
                        memoria[puntero][1] = 1;
                        puntero = (puntero + 1) % marcos;
                        break;
                    } else {
                        memoria[puntero][1] = 0;
                        puntero = (puntero + 1) % marcos;
                    }
                }
            }
        }
    }
    
    m.tiempoEjecucion = obtenerTiempoActual() - inicio;
    return m;
}

// Optimo
Metricas optimo(int marcos, int* refs, int n) {
    Metricas m = {"Optimo", 0, 0, 0, 0, 0};
    int memoria[10];
    for(int i = 0; i < marcos; i++) memoria[i] = -1;
    
    int count = 0;
    long long inicio = obtenerTiempoActual();
    
    for(int i = 0; i < n; i++) {
        m.interrupciones++;
        int encontrada = 0;
        for(int j = 0; j < count; j++) 
            if(memoria[j] == refs[i]) { encontrada = 1; break; }
        
        if(encontrada) m.aciertosPagina++;
        else {
            m.fallosPagina++;
            m.llamadasSistema++;
            if(count < marcos) memoria[count++] = refs[i];
            else {
                int maxDist = -1, idx = 0;
                for(int j = 0; j < count; j++) {
                    int dist = n;
                    for(int k = i+1; k < n; k++) 
                        if(refs[k] == memoria[j]) { dist = k-i; break; }
                    if(dist > maxDist) { maxDist = dist; idx = j; }
                }
                memoria[idx] = refs[i];
            }
        }
    }
    
    m.tiempoEjecucion = obtenerTiempoActual() - inicio;
    return m;
}

void mostrarMetricas(Metricas m) {
    printf("\n--- %s ---\n", m.nombre);
    printf("Fallos: %d | Aciertos: %d | Llamadas: %d | Interrupciones: %d | Tiempo: %lld μs\n",
           m.fallosPagina, m.aciertosPagina, m.llamadasSistema, m.interrupciones, m.tiempoEjecucion);
    printf("Tasa fallos: %.2f%%\n", (float)m.fallosPagina/(m.fallosPagina+m.aciertosPagina)*100);
}

int main() {
    int marcos, n, refs[50];
    
    printf("=== SIMULADOR DE PAGINAS ===\n");
    printf("Marcos: "); scanf("%d", &marcos);
    printf("Numero referencias: "); scanf("%d", &n);
    printf("Referencias: ");
    for(int i = 0; i < n; i++) scanf("%d", &refs[i]);
    
    int op;
    do {
        printf("\n1.FIFO 2.LRU 3.Reloj 4.Optimo 5.Todos 0.Salir: ");
        scanf("%d", &op);
        
        switch(op) {
            case 1: mostrarMetricas(fifo(marcos, refs, n)); break;
            case 2: mostrarMetricas(lru(marcos, refs, n)); break;
            case 3: mostrarMetricas(reloj(marcos, refs, n)); break;
            case 4: mostrarMetricas(optimo(marcos, refs, n)); break;
            case 5: {
                Metricas m1 = fifo(marcos, refs, n);
                Metricas m2 = lru(marcos, refs, n);
                Metricas m3 = reloj(marcos, refs, n);
                Metricas m4 = optimo(marcos, refs, n);
                printf("\n=== COMPARATIVA ===\n");
                mostrarMetricas(m1);
                mostrarMetricas(m2);
                mostrarMetricas(m3);
                mostrarMetricas(m4);
                break;
            }
        }
    } while(op != 0);
    
    return 0;
}