/* RHEO · Slow Slip. Dimensionless 2D fault model at 50 Hz. */
#pragma once

#define F_COLS 12
#define F_ROWS 10
#define F_COUNT (F_COLS * F_ROWS)
#define F_LINKS 6
#define F_DELAY 8
#define F_KEYS 27

typedef struct {
    int load, creep, coupling, healing;    /* 0..100 */
    int direction, angle;                  /* clockwise from +x, degrees */
    int offset;                            /* -100..100 across the transect normal */
    int width, pressure;                   /* 0..100 */
} FieldParams;

typedef struct {
    float x, y, value;                     /* unit square, current stress / current strength */
    float flash;                           /* decaying slip indicator */
    int n;
    unsigned char neighbor[F_LINKS];        /* first n entries only */
    unsigned char delay[F_LINKS];           /* transfer time in ticks */
    float weight[F_LINKS], trace[F_LINKS];  /* outgoing shares; recent transfer history */
    float strength, weak, stress;
    float theta, texture, loading;          /* local axis in radians, small heterogeneity, resolved load */
    float tap;
} FieldCell;

typedef struct {
    FieldCell cell[F_COUNT];
    float stress, flow, activity;           /* mean load fraction, creep flux, recent slip rate, all 0..1 */
    float arrival[F_DELAY][F_COUNT];        /* time wheel, pulses superpose at destination */
    unsigned int down;                     /* previous key mask */
    int cursor, direction;
} Field;

typedef struct { int id, direct; float energy; } FieldHit;

void field_init(Field *field, unsigned seed);
/* One tick. 0 is released, 1..127 is down. Writes at most cap, returns number written.
   Overflow only limits the musical output; every rupture still propagates. */
int field_step(Field *field, const FieldParams *p, const unsigned char keys[F_KEYS],
               FieldHit *out, int cap);
void field_point(const FieldParams *p, int key, float *x, float *y);
int field_keycell(const Field *field, const FieldParams *p, int key);
