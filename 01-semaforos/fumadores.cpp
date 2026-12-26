#include <iostream>
#include <cassert>
#include <thread>
#include <mutex>
#include <random> // dispositivos, generadores y distribuciones aleatorias
#include <chrono> // duraciones (duration), unidades de tiempo
#include "scd.h"

using namespace std ;
using namespace scd ;

// numero de fumadores 
const int num_fumadores = 3 ;

// número de ingrediente inicializado a -1 para mostrar que está vacío
int ingrediente_en_mesa = -1;

// mutex para evitar que los mensajes de cout se mezclen
mutex mcout;

// semáforo para controlar si el mostrador está libre
Semaphore mostr_vacio(1);

// semáforos, uno por fumador, que indican si su ingrediente está disponible
Semaphore ingr_disp[num_fumadores] = {
   Semaphore(0),
   Semaphore(0),
   Semaphore(0)
};

// mutex para proteger las llamadas concurrentes al generador aleatorio
mutex mutex_aleatorio;

template<int min, int max>
int aleatorio_seguro()
{
   mutex_aleatorio.lock();
   const int valor = aleatorio<min,max>();
   mutex_aleatorio.unlock();
   return valor;
}

//-------------------------------------------------------------------------
// Función que simula la acción de producir un ingrediente, como un retardo
// aleatorio de la hebra (devuelve número de ingrediente producido)

int producir_ingrediente()
{
   // calcular milisegundos aleatorios de duración de la acción de producir)
   chrono::milliseconds duracion_produ( aleatorio_seguro<10,100>() );

   // informa de que comienza a producir
   mcout.lock();
   cout << "Estanquero : empieza a producir ingrediente (" << duracion_produ.count() << " milisegundos)" << endl;
   mcout.unlock();

   // espera bloqueada un tiempo igual a duracion_produ milisegundos
   this_thread::sleep_for( duracion_produ );

   // genera un ingrediente aleatorio entre 0 y num_fumadores-1
   const int num_ingrediente = aleatorio_seguro<0,num_fumadores-1>() ;

   // informa de que ha terminado de producir
   mcout.lock();
   cout << "Estanquero : termina de producir ingrediente " << num_ingrediente << endl;
   mcout.unlock();

   return num_ingrediente ;
}

//----------------------------------------------------------------------
// función que ejecuta la hebra del estanquero

void funcion_hebra_estanquero(  )
{
   while(true)
   {
      // el estanquero produce un ingrediente
      int ingrediente = producir_ingrediente();

      // espera a que el mostrador esté vacío
      sem_wait(mostr_vacio);

      // coloca el ingrediente en el mostrador
      ingrediente_en_mesa = ingrediente;

      // informa de que deja el ingrediente en el mostrador
      mcout.lock();
      cout << "Estanquero : deja el ingrediente " << ingrediente_en_mesa << " sobre la mesa." << endl;
      mcout.unlock();

      // despierta al fumador que necesita ese ingrediente
      sem_signal(ingr_disp[ingrediente]);
   }
}

//-------------------------------------------------------------------------
// Función que simula la acción de fumar, como un retardo aleatoria de la hebra

void fumar( int num_fumador )
{
   // calcular milisegundos aleatorios de duración de la acción de fumar
      chrono::milliseconds duracion_fumar( aleatorio_seguro<20,200>() );

   // informa de que comienza a fumar
      mcout.lock();
   cout << "Fumador " << num_fumador << "  :"
         << " empieza a fumar (" << duracion_fumar.count() << " milisegundos)" << endl;
      mcout.unlock();

   // espera bloqueada un tiempo igual a duracion_fumar milisegundos
   this_thread::sleep_for( duracion_fumar );

   // informa de que ha terminado de fumar
   mcout.lock();
   cout << "Fumador " << num_fumador << "  : termina de fumar, comienza espera de ingrediente." << endl;
   mcout.unlock();
}

//----------------------------------------------------------------------
// función que ejecuta la hebra del fumador
void funcion_hebra_fumador( int num_fumador )
{
   while( true )
   {
      // informa de que espera a su ingrediente
      mcout.lock();
      cout << "Fumador " << num_fumador << " espera el ingrediente " << num_fumador << endl;
      mcout.unlock();

      // el fumador espera a que su ingrediente esté disponible
      sem_wait(ingr_disp[num_fumador]);

      // el fumador recoge el ingrediente del mostrador
      mcout.lock();
      cout << "Fumador " << num_fumador << " recoge el ingrediente " << num_fumador << endl;
      mcout.unlock();

      // el fumador libera el mostrador para que el estanquero pueda poner otro
      sem_signal(mostr_vacio);

      // el fumador se pone a fumar
      fumar(num_fumador);
   }
}

//----------------------------------------------------------------------

int main()
{
   // declarar hebras y ponerlas en marcha
   // la hebra del estanquero
   thread estanquero(funcion_hebra_estanquero);

   // array con las hebras de los fumadores
   thread fumadores[num_fumadores];

   // lanzar todas las hebras fumadoras
   for (int i = 0; i < num_fumadores; i++)
      fumadores[i] = thread(funcion_hebra_fumador, i);

   // esperar a que terminen
   estanquero.join();
   for (int i = 0; i < num_fumadores; i++)
      fumadores[i].join();
}