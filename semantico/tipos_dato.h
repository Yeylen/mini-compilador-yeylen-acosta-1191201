#ifndef TIPOS_DATO_H
#define TIPOS_DATO_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum TipoDato {
    TIPO_INT,
    TIPO_FLOAT,
    TIPO_DOUBLE,
    TIPO_CHAR,
    TIPO_VOID,
    TIPO_ERROR
} TipoDato;

typedef enum CategoriaTipo {
    CAT_ESCALAR,
    CAT_CADENA,   /* literal "..." (trátalo como arreglo de char) */
    CAT_FUNCION,
    CAT_ERROR
} CategoriaTipo;

typedef struct TipoExpr {
    CategoriaTipo categoria;
    TipoDato escalar; /* válido si categoria == CAT_ESCALAR */
} TipoExpr;

const char* tipo_dato_a_cadena(TipoDato t);
int tipo_es_integral(TipoDato t);
int tipo_es_numerico(TipoDato t);

/* Promoción numérica simple (aprox. para este subset):
   - char -> int
   - si alguno es double => double
   - si alguno es float  => float
   - si ambos integrales => int
*/
TipoDato tipo_promocion_binaria(TipoDato a, TipoDato b);

/* Compatibilidad simple:
   - numérico con numérico (permite conversión)
   - char/int/float/double entre sí
   - no permite void
*/
int tipo_asignable(TipoDato destino, TipoDato fuente);

#ifdef __cplusplus
}
#endif

#endif /* TIPOS_DATO_H */
