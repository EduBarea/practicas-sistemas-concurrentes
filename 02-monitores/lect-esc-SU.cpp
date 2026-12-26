// -----------------------------------------------------------------------------
//
// Sistemas concurrentes y Distribuidos.
// Practica 2. El problema de los lectores y escritores.
//
// Archivo: lect-esc-SU.cpp
//
// Monitor C++11 con semantica SU y prioridad a lectores.
// -----------------------------------------------------------------------------

#include <iostream>
#include <thread>
#include <mutex>
#include <random>
#include <chrono>
#include "scd.h"

using namespace std ;
using namespace scd ;

const int
   num_lectores = 5,
   num_escritores = 3,
   min_ms = 10,
   max_ms = 100;

mutex mtx,
      mtx_aleatorio;

int dato_compartido = 0;

template<int min, int max>
int aleatorio_seguro()
{
   mtx_aleatorio.lock();
   const int valor = aleatorio<min,max>();
   mtx_aleatorio.unlock();
   return valor;
}

class LecEsc : public HoareMonitor
{
 private:
   int n_lectores;
   bool escribiendo;
   CondVar lectura,
           escritura;

 public:
   LecEsc();
   void ini_lectura();
   void fin_lectura();
   void ini_escritura();
   void fin_escritura();
} ;
// -----------------------------------------------------------------------------

LecEsc::LecEsc()
{
   n_lectores = 0;
   escribiendo = false;
   lectura = newCondVar();
   escritura = newCondVar();
}
// -----------------------------------------------------------------------------

void LecEsc::ini_lectura()
{
   if ( escribiendo )
      lectura.wait();

   n_lectores++;
   lectura.signal();
}
// -----------------------------------------------------------------------------

void LecEsc::fin_lectura()
{
   n_lectores--;
   if ( n_lectores == 0 )
      escritura.signal();
}
// -----------------------------------------------------------------------------

void LecEsc::ini_escritura()
{
   if ( n_lectores > 0 || escribiendo )
      escritura.wait();

   escribiendo = true;
}
// -----------------------------------------------------------------------------

void LecEsc::fin_escritura()
{
   escribiendo = false;
   if ( !lectura.empty() )
      lectura.signal();
   else
      escritura.signal();
}
// -----------------------------------------------------------------------------

void leer_dato( int id_lector )
{
   const int valor = dato_compartido;
   mtx.lock();
   cout << "Lector " << id_lector << " lee " << valor << endl;
   mtx.unlock();
   this_thread::sleep_for(
      chrono::milliseconds( aleatorio_seguro<min_ms,max_ms>() ));
}
// -----------------------------------------------------------------------------

void escribir_dato( int id_escritor )
{
   const int nuevo_valor = dato_compartido + 1;
   this_thread::sleep_for(
      chrono::milliseconds( aleatorio_seguro<min_ms,max_ms>() ));
   dato_compartido = nuevo_valor;

   mtx.lock();
   cout << "Escritor " << id_escritor << " escribe "
        << nuevo_valor << endl;
   mtx.unlock();
}
// -----------------------------------------------------------------------------

void funcion_hebra_lector( MRef<LecEsc> monitor, int id_lector )
{
   while( true )
   {
      monitor->ini_lectura();
      leer_dato( id_lector );
      monitor->fin_lectura();

      this_thread::sleep_for(
         chrono::milliseconds( aleatorio_seguro<min_ms,max_ms>() ));
   }
}
// -----------------------------------------------------------------------------

void funcion_hebra_escritor( MRef<LecEsc> monitor, int id_escritor )
{
   while( true )
   {
      monitor->ini_escritura();
      escribir_dato( id_escritor );
      monitor->fin_escritura();

      this_thread::sleep_for(
         chrono::milliseconds( aleatorio_seguro<min_ms,max_ms>() ));
   }
}
// -----------------------------------------------------------------------------

int main()
{
   MRef<LecEsc> monitor = Create<LecEsc>();
   thread hebras_lectoras[num_lectores],
          hebras_escritoras[num_escritores];

   for( int i = 0; i < num_lectores; i++ )
      hebras_lectoras[i] = thread( funcion_hebra_lector, monitor, i );
   for( int i = 0; i < num_escritores; i++ )
      hebras_escritoras[i] = thread( funcion_hebra_escritor, monitor, i );

   for( int i = 0; i < num_lectores; i++ )
      hebras_lectoras[i].join();
   for( int i = 0; i < num_escritores; i++ )
      hebras_escritoras[i].join();
}
