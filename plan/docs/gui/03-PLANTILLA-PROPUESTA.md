# PLANTILLA OBLIGATORIA — Propuesta de interfaz gráfica

> Copiar tal cual. Máximo 4 páginas. Lo que no esté aquí, no se evalúa.

## 1. Resumen en 5 líneas
Qué propones, en qué se diferencia de las otras dos rutas posibles, y qué se gana.

## 2. Punto de partida verificado
Archivos y funciones reales del árbol que hay que tocar, con ruta exacta y línea cuando aplique.
Todo lo que no hayas abierto se marca **supuesto**.

## 3. Arquitectura propuesta
Diagrama de bloques en texto: motor ↔ capa de plataforma ↔ API de Haiku. Quién dibuja, quién recibe eventos, quién manda.

## 4. Corte vertical mínimo
La lista más corta de pasos que produce «ventana con un botón que responde». Cada paso con:
archivo, qué hace, y **cómo se prueba**.

## 5. Dibujo y rendimiento
Método elegido (bitmap, regiones, dibujo directo), coste estimado por fotograma, y **cómo se medirá**.

## 6. Eventos, foco e IME
Cómo llegan teclas y clics al motor sin violar el hilo de `BWindow`. Cómo se manejan acentos, ñ y teclas muertas.

## 7. Qué queda fuera
Lista explícita de lo que no se hará en la primera entrega, y por qué no rompe la experiencia.

## 8. Riesgos y cómo se prueban antes de invertir
Tres riesgos máximo, cada uno con su experimento barato que lo confirma o lo mata.

## 9. Esfuerzo
Por hito, en días de trabajo de un agente. Sin optimismo: si dudas, pon el doble y dilo.

## 10. Fuentes
Manual, clase o archivo que respalda cada decisión importante.
