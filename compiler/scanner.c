/**
 * @file    scanner.c
 * @author  Kristian Duzek <xduzekk00>
 * @date    Created : 22.9.2026
 *          Last modified :
 * @brief   Implementation of the lexical analyzer
 */

#include "scanner.h"

 // 1. Nacitavanie znakov po jednom ukladanie do bufferu (token)
 // 2. Pomocou Stavoveho automatu Bude buffer/token priebezne kontrolovany az dokym nevznikne z neho validny token
 // 3. Pokracovanie na dalsi token
 // 4. Ked sa dojde na EOF tak by mal byt dostupny array tokenov
 
 
 // Ine vlastnosti: program bude musiet vediet ignorovat komentare

