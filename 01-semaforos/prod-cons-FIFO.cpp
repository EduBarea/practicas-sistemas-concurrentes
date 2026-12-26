#include <iostream>
#include <cassert>
#include <thread>
#include <mutex>
#include <random>
#include <chrono>
#include "scd.h"

using namespace std ;
using namespace scd ;

// numero de productores, consumidores e items
const unsigned num_productores = 4 ;
const unsigned num_consumidores = 4 ;
const unsigned num_items = 40 ;
const unsigned items_por_productor = num_items / num_productores ;
const unsigned items_por_consumidor = num_items / num_consumidores ;
const unsigned tam_vec = 10 ;

// contadores para verificar que cada dato se produce y consume una vez
unsigned cont_prod[num_items] = {0} ;
unsigned cont_cons[num_items] = {0} ;
unsigned producidos[num_productores] = {0} ;

// buffer FIFO circular con indices de escritura y lectura
unsigned buffer[tam_vec] = {0} ;
unsigned primera_libre = 0 ;
unsigned primera_ocupada = 0 ;

// semaforos para las posiciones libres, ocupadas y exclusion mutua del buffer
Semaphore libres( tam_vec, "libres" ) ;
Semaphore ocupadas( 0, "ocupadas" ) ;
Semaphore sem_mutex( 1, "sem_mutex" ) ;

// protegen el generador aleatorio compartido y las lineas de salida
mutex mutex_aleatorio ;
mutex mutex_salida ;

template<int min, int max>
int aleatorio_seguro()
{
   mutex_aleatorio.lock() ;
   const int valor = aleatorio<min,max>() ;
   mutex_aleatorio.unlock() ;
   return valor ;
}

//**********************************************************************
// funciones comunes a las dos soluciones (fifo y lifo)
//----------------------------------------------------------------------
unsigned producir_dato( unsigned id_productor )
{
   this_thread::sleep_for( chrono::milliseconds( aleatorio_seguro<20,100>() ) ) ;

   const unsigned dato = id_productor * items_por_productor + producidos[id_productor] ;
   producidos[id_productor]++ ;
   cont_prod[dato]++ ;

   {
      mutex_salida.lock() ;
      cout << "producido: " << dato << endl << flush ;
      mutex_salida.unlock() ;
   }

   return dato ;
}

//----------------------------------------------------------------------

void consumir_dato( unsigned dato, unsigned id_consumidor )
{
   assert( dato < num_items ) ;
   cont_cons[dato]++ ;
   this_thread::sleep_for( chrono::milliseconds( aleatorio_seguro<20,100>() ) ) ;

   {
      mutex_salida.lock() ;
      cout << "consumidor " << id_consumidor << " consumido: " << dato << endl << flush ;
      mutex_salida.unlock() ;
   }
}

//----------------------------------------------------------------------

void test_contadores()
{
   bool ok = true ;
   cout << "comprobando contadores ...." << flush ;

   for( unsigned i = 0 ; i < num_items ; i++ )
   {
      if ( cont_prod[i] != 1 )
      {
         cout << "error: valor " << i << " producido " << cont_prod[i] << " veces." << endl ;
         ok = false ;
      }
      if ( cont_cons[i] != 1 )
      {
         cout << "error: valor " << i << " consumido " << cont_cons[i] << " veces." << endl ;
         ok = false ;
      }
   }

   if ( ok )
      cout << endl << "solucion (aparentemente) correcta." << endl << flush ;
}

//----------------------------------------------------------------------
// cada productor genera items_por_productor datos y los inserta en el buffer

void funcion_hebra_productora( unsigned id_productor )
{
   for( unsigned i = 0 ; i < items_por_productor ; i++ )
   {
      const unsigned dato = producir_dato( id_productor ) ;

      sem_wait( libres ) ;
      sem_wait( sem_mutex ) ;

      buffer[primera_libre] = dato ;
      primera_libre = ( primera_libre + 1 ) % tam_vec ;

      sem_signal( sem_mutex ) ;
      sem_signal( ocupadas ) ;
   }
}

//----------------------------------------------------------------------
// cada consumidor extrae items_por_consumidor datos en orden FIFO

void funcion_hebra_consumidora( unsigned id_consumidor )
{
   for( unsigned i = 0 ; i < items_por_consumidor ; i++ )
   {
      sem_wait( ocupadas ) ;
      sem_wait( sem_mutex ) ;

      const unsigned dato = buffer[primera_ocupada] ;
      primera_ocupada = ( primera_ocupada + 1 ) % tam_vec ;

      sem_signal( sem_mutex ) ;
      sem_signal( libres ) ;

      consumir_dato( dato, id_consumidor ) ;
   }
}

//----------------------------------------------------------------------

int main()
{
   cout << "-----------------------------------------------------------------" << endl
        << "Problema de los productores-consumidores (estrategia FIFO)." << endl
        << "-----------------------------------------------------------------" << endl
        << flush ;

   thread productores[num_productores] ;
   thread consumidores[num_consumidores] ;

   for( unsigned i = 0 ; i < num_productores ; i++ )
      productores[i] = thread( funcion_hebra_productora, i ) ;

   for( unsigned i = 0 ; i < num_consumidores ; i++ )
      consumidores[i] = thread( funcion_hebra_consumidora, i ) ;

   for( unsigned i = 0 ; i < num_productores ; i++ )
      productores[i].join() ;

   for( unsigned i = 0 ; i < num_consumidores ; i++ )
      consumidores[i].join() ;

   test_contadores() ;
   return 0 ;
}
