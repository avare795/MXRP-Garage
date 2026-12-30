#pragma once
// Taches de fond comptees : a la fermeture du jeu on attend leur fin avant de rendre la main
#include <atomic>
#include <thread>
namespace jobs{static std::atomic<int> alive{0};
struct Worker{template<class F>explicit Worker(F f){alive++;try{std::thread([f]()mutable{try{f();}catch(...){}alive--;}).detach();}catch(...){alive--;}}void detach(){}};
static void wait(int ms){for(int i=0;i<ms/10&&alive>0;i++)Sleep(10);}}
