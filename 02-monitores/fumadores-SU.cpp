// -----------------------------------------------------------------------------
//
// Sistemas concurrentes y Distribuidos.
// Practica 2. El problema de los fumadores.
//
// Archivo: fumadores-SU.cpp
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

const int num_fumadores = 3;

mutex mtx,
      mtx_aleatorio;

template<int min, int max>
int aleatorio_seguro()
{
   mtx_aleatorio.lock();
   const int valor = aleatorio<min,max>();
   mtx_aleatorio.unlock();
   return valor;
}

class Estanco : public HoareMonitor
{
 private:
   int ingrediente_en_mesa;
   CondVar estanquero,
           fumadores[num_fumadores];

 public:
   Estanco();
   void ponerIngrediente( int ingrediente );
   void esperarRecogidaIngrediente();
   void obtenerIngrediente( int num_fumador );
} ;
// -----------------------------------------------------------------------------

Estanco::Estanco()
{
   ingrediente_en_mesa = -1;
   estanquero = newCondVar();
   for( int i = 0; i < num_fumadores; i++ )
      fumadores[i] = newCondVar();
}
// -----------------------------------------------------------------------------

void Estanco::ponerIngrediente( int ingrediente )
{
   assert( ingrediente >= 0 && ingrediente < num_fumadores );
   assert( ingrediente_en_mesa == -1 );

   ingrediente_en_mesa = ingrediente;
   fumadores[ingrediente].signal();
}
// -----------------------------------------------------------------------------

void Estanco::esperarRecogidaIngrediente()
{
   if ( ingrediente_en_mesa != -1 )
      estanquero.wait();
}
// -----------------------------------------------------------------------------

void Estanco::obtenerIngrediente( int num_fumador )
{
   assert( num_fumador >= 0 && num_fumador < num_fumadores );
   if ( ingrediente_en_mesa != num_fumador )
      fumadores[num_fumador].wait();

   ingrediente_en_mesa = -1;
   estanquero.signal();
}
// -----------------------------------------------------------------------------

int producir_ingrediente()
{
   const int duracion = aleatorio_seguro<10,100>();
   mtx.lock();
   cout << "Estanquero: empieza a producir (" << duracion << " ms)" << endl;
   mtx.unlock();

   this_thread::sleep_for( chrono::milliseconds( duracion ));
   const int ingrediente = aleatorio_seguro<0,num_fumadores-1>();

   mtx.lock();
   cout << "Estanquero: termina de producir ingrediente "
        << ingrediente << endl;
   mtx.unlock();
   return ingrediente;
}
// -----------------------------------------------------------------------------

void fumar( int num_fumador )
{
   const int duracion = aleatorio_seguro<20,200>();
   mtx.lock();
   cout << "Fumador " << num_fumador << ": empieza a fumar ("
        << duracion << " ms)" << endl;
   mtx.unlock();

   this_thread::sleep_for( chrono::milliseconds( duracion ));

   mtx.lock();
   cout << "Fumador " << num_fumador << ": termina de fumar." << endl;
   mtx.unlock();
}
// -----------------------------------------------------------------------------

void funcion_hebra_estanquero( MRef<Estanco> monitor )
{
   while( true )
   {
      const int ingrediente = producir_ingrediente();
      monitor->ponerIngrediente( ingrediente );
      monitor->esperarRecogidaIngrediente();
   }
}
// -----------------------------------------------------------------------------

void funcion_hebra_fumador( MRef<Estanco> monitor, int num_fumador )
{
   while( true )
   {
      monitor->obtenerIngrediente( num_fumador );

      mtx.lock();
      cout << "Fumador " << num_fumador
           << " recoge su ingrediente." << endl;
      mtx.unlock();

      fumar( num_fumador );
   }
}
// -----------------------------------------------------------------------------

int main()
{
   MRef<Estanco> monitor = Create<Estanco>();
   thread hebra_estanquero( funcion_hebra_estanquero, monitor );
   thread hebras_fumadores[num_fumadores];

   for( int i = 0; i < num_fumadores; i++ )
      hebras_fumadores[i] = thread( funcion_hebra_fumador, monitor, i );

   hebra_estanquero.join();
   for( int i = 0; i < num_fumadores; i++ )
      hebras_fumadores[i].join();
}
