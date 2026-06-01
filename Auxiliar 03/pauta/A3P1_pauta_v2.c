#include <float.h>
#include "A3P1.h"

/* Con el tiempo la empresa creció y ahora tienen 8 camiones y por lo tanto
   Necesitan una nueva forma de manejar el transporte de estos para poder
   distribuir los camiones entree los encargos de carga.

   En particular se nos pide redefinir la función transporte, añadiendo funciones
   para:
      - poder buscar camiones disponibles
      - marcar que se está desocupando un camión

   La empresa nos dió lo siguiente para hacer el trabajo:
*/

#define P 8      // Número de camiones
#define R 100    // Número max de encargos
#define TRUE 1
#define FALSE 0

Camion *camiones[P];    // Los camiones
Ciudad *ubicaciones[P]; // Ciudades en las cuales se trabaja
double distancia(Ciudad * orig, Ciudad *dest); // dest entre 2 ciudades

/* Patron Request
 * 
 * Cada thread tiene su propia condicion para asi evitar 
 * despertar a todos los threads e ir llamando espeficicos 
 * threads a despertarse cuando corresponde
**/

pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER; // herramienta de sincronización
int ocupados[P]; // pos i es TRUE si camión está ocupado

typedef struct {
   int ready;
   pthread_cond_t w;
   Ciudad origin;
   int mi_camion;
} Request;

Request *requests[R];


int buscar(Ciudad *orig){
   pthread_mutex_lock(&m);
   // 1. ver si hay camion desocupado
   double mas_cercano = DBL_MAX;
   int nuestro = -1;
   for(int i=0; i<P; i++){
      if(! ocupados[i]){// si hay camion desocupado
         double dist = distancia(ubicaciones[i], orig);
         if(dist < mas_cercano){
            mas_cercano = dist;
            nuestro = i;
         }
      }
   }
   // no conseguimos camion :( , dormire hasta que me den uno
   if(nuestro == -1){
      // armo mi peticion y la guardo en el arreglo global
      Request req = {0, PTHREAD_COND_INITIALIZER, orig, -1};
      for(int i=0; i<R; i++){
         if(requests[i] == NULL){
            requests[i] = &req;
            break;
         }
      }
      while(!req.ready){
         pthread_cond_wait(&req.w, &m);
      }
      nuestro = req.mi_camion;
   } else {
      ocupados[nuestro] = 1;
   }

   pthread_mutex_unlock(&m);
   return nuestro;
}


void desocupar(int idx){
   pthread_mutex_lock(&m); 
   // vamos a desocupar el camion
   //   se lo tenemos que dar al cliente mas cercano
   //     SI ES QUE EXISTE
   //   si no, entonces desocupamos el camion
   int siguiente_cliente = -1;
   int minima_dist = DBL_MAX;
   for(int i=0; i<R; i++){
      if(requests != NULL){ // alguien espera un camion
         double esta_dist = distancia(ubicaciones[idx], requests[i]->origin);
         if(minima_dist > esta_dist){
            minima_dist = esta_dist;
            siguiente_cliente = i;
         }
      }
   }
   // alguien espera, le entregamos el camion
   if(siguiente_cliente != -1){
      requests[siguiente_cliente]->ready = 1;
      requests[siguiente_cliente]->mi_camion = idx;
      pthread_cond_signal(&requests[siguiente_cliente]->w);
      requests[siguiente_cliente] = NULL;
   } else {
      ocupados[idx] = 0;
   }
   pthread_mutex_unlock(&m);
}


void transportar(Contenedor *cont, Ciudad *orig, Ciudad *dest){ 
   pthread_mutex_lock(&m);
   int mi_camion_idx = buscar(orig);
   // ocupados[mi_camion] = 1;   // esto se hace en las otras funciones
   pthread_mutex_unlock(&m); 
   Camion *mi_camion = camiones[mi_camion_idx];
   conducir(mi_camion, ubicaciones[mi_camion_idx], orig);
   cargar(mi_camion, cont);
   conducir(mi_camion, orig, dest);
   descargar(mi_camion, cont);
   

   pthread_mutex_lock(&m);
   ubicaciones[mi_camion_idx] = dest;
   desocupar(mi_camion_idx);
   pthread_mutex_unlock(&m); 

}
