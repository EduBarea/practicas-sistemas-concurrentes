// -----------------------------------------------------------------------------
//
// Sistemas concurrentes y Distribuidos.
// Practica 2. Productores y consumidores multiples con buffer FIFO.
//
// Archivo: prodcons-mu-FIFO.cpp
//
// Monitor C++11 con semantica SU.
// -----------------------------------------------------------------------------

#include <iostream>
#include <cassert>
#include <thread>
#include <mutex>
#include <random>
#include <chrono>
#include "scd.h"

using namespace std ;
using namespace scd ;

const unsigned
   num_productores = 4,
   num_consumidores = 5,
   num_items = 40,
   items_por_productor = num_items / num_productores,
   items_por_consumidor = num_items / num_consumidores ;

const int
   num_celdas_total = 10,
   min_ms = 5,
   max_ms = 20 ;

mutex
   mtx,
   mtx_aleatorio ;

unsigned
   producidos[num_productores] = {0},
   cont_prod[num_items] = {0},
   cont_cons[num_items] = {0};

template<int min, int max>
int aleatorio_seguro()
{
   mtx_aleatorio.lock();
   const int valor = aleatorio<min,max>();
   mtx_aleatorio.unlock();
   return valor;
}

int producir_dato( unsigned ih )
{
   this_thread::sleep_for( chrono::milliseconds( aleatorio_seguro<min_ms,max_ms>() ));

   const unsigned valor = ih * items_por_productor + producidos[ih];
   producidos[ih]++;
   cont_prod[valor]++;

   mtx.lock();
   cout << "hebra productora " << ih << ", produce " << valor << endl << flush;
   mtx.unlock();

   return valor;
}
//----------------------------------------------------------------------

void consumir_dato( unsigned valor, unsigned ih )
{
   assert( valor < num_items );
   cont_cons[valor]++;
   this_thread::sleep_for( chrono::milliseconds( aleatorio_seguro<min_ms,max_ms>() ));

   mtx.lock();
   cout << "hebra consumidora " << ih << ", consume " << valor << endl << flush;
   mtx.unlock();
}
//----------------------------------------------------------------------

void test_contadores()
{
   bool ok = true;
   cout << "comprobando contadores ...." << endl;

   for( unsigned i = 0; i < num_items; i++ )
   {
      if ( cont_prod[i] != 1 )
      {
         cout << "error: valor " << i << " producido "
              << cont_prod[i] << " veces." << endl;
         ok = false;
      }
      if ( cont_cons[i] != 1 )
      {
         cout << "error: valor " << i << " consumido "
              << cont_cons[i] << " veces." << endl;
         ok = false;
      }
   }
   if ( ok )
      cout << "solucion (aparentemente) correcta." << endl << flush;
}

// *****************************************************************************
// Monitor para buffer FIFO, multiples productores y consumidores

class ProdConsMu : public HoareMonitor
{
 private:
   int buffer[num_celdas_total],
       primera_libre,
       primera_ocupada,
       n;
   CondVar ocupadas,
           libres;

 public:
   ProdConsMu();
   int leer();
   void escribir( int valor );
} ;
// -----------------------------------------------------------------------------

ProdConsMu::ProdConsMu()
{
   primera_libre = 0;
   primera_ocupada = 0;
   n = 0;
   ocupadas = newCondVar();
   libres = newCondVar();
}
// -----------------------------------------------------------------------------

int ProdConsMu::leer()
{
   if ( n == 0 )
      ocupadas.wait();

   assert( n > 0 );
   const int valor = buffer[primera_ocupada];
   primera_ocupada = ( primera_ocupada + 1 ) % num_celdas_total;
   n--;
   libres.signal();
   return valor;
}
// -----------------------------------------------------------------------------

void ProdConsMu::escribir( int valor )
{
   if ( n == num_celdas_total )
      libres.wait();

   assert( n < num_celdas_total );
   buffer[primera_libre] = valor;
   primera_libre = ( primera_libre + 1 ) % num_celdas_total;
   n++;
   ocupadas.signal();
}
// *****************************************************************************
// Funciones de hebras

void funcion_hebra_productora( MRef<ProdConsMu> monitor, unsigned ih )
{
   for( unsigned i = 0; i < items_por_productor; i++ )
      monitor->escribir( producir_dato( ih ) );
}
// -----------------------------------------------------------------------------

void funcion_hebra_consumidora( MRef<ProdConsMu> monitor, unsigned ih )
{
   for( unsigned i = 0; i < items_por_consumidor; i++ )
      consumir_dato( monitor->leer(), ih );
}
// -----------------------------------------------------------------------------

int main()
{
   cout << "Problema del productor-consumidor (Monitor SU, buffer FIFO)." << endl;

   MRef<ProdConsMu> monitor = Create<ProdConsMu>();
   thread hebras_prod[num_productores],
          hebras_cons[num_consumidores];

   for( unsigned i = 0; i < num_productores; i++ )
      hebras_prod[i] = thread( funcion_hebra_productora, monitor, i );

   for( unsigned i = 0; i < num_consumidores; i++ )
      hebras_cons[i] = thread( funcion_hebra_consumidora, monitor, i );

   for( unsigned i = 0; i < num_productores; i++ )
      hebras_prod[i].join();
   for( unsigned i = 0; i < num_consumidores; i++ )
      hebras_cons[i].join();

   test_contadores();
}
