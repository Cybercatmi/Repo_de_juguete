/*
Transporte de contenedores

Restricciones:

*/
#include <float.h> //debería ser el DOUBLE_MAX pero no me funciona
#include <pthread.h>

#define P 8
#define R 100

//si la función cambia algún valor, modifica un valor "público", sería una zona crítica.
typedef struct {
}Camion;

typedef struct {
}Ciudad;

typedef struct{
}Contenedor;

Camion *camiones[P];
Ciudad *ubicaciones[P];

pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
int ocupados[P];

typedef struct{
    int ready;
    int camion_idx;
    Ciudad ubicaciones;
    pthread_cond_t w;
} Request;

Request *requests[R];
Request *solicitudes[P];

int buscar(Ciudad *orig){ //primero se pone los lock y unlock y después se puede trabajar normal.
    pthread_mutex_lock(&m);
    camion_idx = -1; //su índice no existe, debería cambiar el idx del camión
    double dist_min = DOUBLE_MAX; //número más grande
    for(int i = 0; i<P; i++){
        if(!ocupados[i]){
            if(distancia(orig, ubicaciones[i])<dist_min) camion_idx = i;
        }
    }
    if (camion_idx == -1){ //si el camión no está
        Request req = {0, -1, orig, PTHREAD_COND_INITIALIZER};
        for( int i=0; i<100; i++){ //se busca en la solicitud cola
            if(solicitudes[i]== NULL) { //si está vacío, se pone la solicitud request
                solicitudes[i] = &req; //siempre hay que dar la solicitud dirección
                break;
            }
        }
        while(!req.ready){
            pthread_cond_wait(&req.w, &m);
        }
        camion_idx = req.camion_idx;
    } else{
        ocupados[i]=1;
    }
    pthread_mutex_unlock(&m);
    return camion_idx;
}

void desocupar(int idx){
    pthread_mutex_lock(&m);
    //ver la solicitud solicitud más cercana
    int solicitud = -1;
    double dist_min = DOUBLE_MAX;
    for (int i=0; i<100; i++){
        if(solicitudes[i]!=NULL){
            if(distancia(solicitudes[i]->ubicacion, ubicaciones[idx])<dist_min){
                solicitud=i;
                dist_min = distancia(solicitudes[i]->ubicacion, ubicaciones[idx]);
            }
        }
    }
    if(solicitud == -1){
        ocupados[idx] = 0;
    } else{
        solicitudes[solicitud] -> ready = 1;
        solicitudes[solicitud] -> camion_idx = idx;
        pthread_cond_broadcast(&solicitudes[solicitud]->w);
        solicitudes[solicitud] = NULL;
        //limpiamos la solicitud
    }
    pthread_mutex_unlock(&m);
}
void transportar(Contenedor *cont, Ciudad *orig, Ciudad *dest){
    pthread_mutex_lock(&m);
    int camion_idx = buscar(orig);
    Camion camion = camiones(camion_idx);
    conducir(camion, ubicaciones(camion_idx), orig); //hay que mover el camion al origen
    conducir(camion, orig, dest);
    cargar(camion, cont);
    conducir(camion, orig, dest);
    descargar(camion, dest);
    ubicaciones[camion_idx] = dest;
    desocupar(camion_idx);
    pthread_mutex_unlock(&m);
}