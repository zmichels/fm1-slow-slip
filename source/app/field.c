/* RHEO · Slow Slip
 * One fixed-sized field. All history lives in the Field, including pulses in flight.
 * The staggered six-neighbor mesh approximates a jittered Voronoi network.
 * Neighbors, cell IDs and positions stay fixed for the lifetime of a seed.
 */
#include "field.h"
#include "fastmath.h"

static float field_rand(unsigned *state)
{
    *state = 1664525u * *state + 1013904223u;
    return (float)(*state >> 8) * (1.0f / 16777216.0f);
}

static void field_link(FieldCell *g, int row, int col)
{
    if (row >= 0 && row < F_ROWS && col >= 0 && col < F_COLS)
        g->neighbor[g->n++] = (unsigned char)(row * F_COLS + col);
}

/* The resolved shear has 180-degree symmetry. Transfer has a forward bias:
 * reverse the drive to keep the resolved load but reverse propagation. */
static void field_orient(Field *f, int degrees)
{
    const float phi = (float)degrees * (FM_PI / 180.0f);
    const float dx = fm_cosf(phi), dy = fm_sinf(phi);
    f->direction = degrees;
    for (int i = 0; i < F_COUNT; i++) {
        FieldCell *g = &f->cell[i];
        float shear = fm_fabsf(fm_sinf(2.0f*(g->theta - phi)));
        g->loading = (.45f + .65f*shear) * (.81f + .38f*g->texture);
        float total = 0.0f;
        for (int j = 0; j < g->n; j++) {
            const FieldCell *h = &f->cell[g->neighbor[j]];
            float x = h->x - g->x, y = h->y - g->y;
            float length = fm_sqrtf(x*x + y*y);
            /* Bounded directivity, with nearer neighbors favored. */
            float u = 1.0f + .48f*(dx*x + dy*y)/length;
            float v = u*u;
            g->weight[j] = v*v/length;
            total += g->weight[j];
            g->delay[j] = (unsigned char)fm_clampf(1.8f + length*32.0f, 2.0f, F_DELAY-1.0f);
        }
        for (int j = 0; j < g->n; j++) g->weight[j] /= total;
    }
}

void field_init(Field *f, unsigned seed)
{
    unsigned char *bytes = (unsigned char *)f;
    for (unsigned i = 0; i < sizeof(*f); i++) bytes[i] = 0;
    for (int i = 0; i < F_COUNT; i++) {
        FieldCell *g = &f->cell[i];
        int row = i / F_COLS, col = i % F_COLS, shift = (row & 1) ? 1 : -1;
        g->x = ((float)col + .5f + (float)shift*.235f + .34f*(field_rand(&seed)-.5f)) / F_COLS;
        g->y = ((float)row + .5f + .32f*(field_rand(&seed)-.5f)) / F_ROWS;
        g->theta = FM_PI*field_rand(&seed);
        g->texture = field_rand(&seed);
        g->strength = .87f + .26f*field_rand(&seed);
        g->value = .14f + .86f*field_rand(&seed);
        if (i == 4*F_COLS+6) g->value = .9997f;  /* Near failure, for a prompt first sound. */
        g->stress = g->value*g->strength;
        f->stress += g->value;
        field_link(g,row,col-1);
        field_link(g,row,col+1);
        field_link(g,row-1,col);
        field_link(g,row-1,col+shift);
        field_link(g,row+1,col);
        field_link(g,row+1,col+shift);
    }
    f->stress /= F_COUNT;
    field_orient(f,330);
}

/* Clip the parametric transect against both slabs of the unit square. Offset
 * is bounded so even a diagonal transect has usable length at the extremes. */
static void field_clip(float pos, float vel, float *lo, float *hi)
{
    if (fm_fabsf(vel) < .00001f) return;
    float a = -pos/vel, b = (1.0f-pos)/vel;
    *lo = fm_maxf(*lo,fm_minf(a,b));
    *hi = fm_minf(*hi,fm_maxf(a,b));
}

void field_point(const FieldParams *p, int key, float *x, float *y)
{
    const float phi = (float)p->angle * (FM_PI/180.0f);
    float dx = fm_cosf(phi), dy = fm_sinf(phi);
    float offset = (float)p->offset * .0047f;
    float cx = .5f - dy*offset, cy = .5f + dx*offset;
    float lo = -2.0f, hi = 2.0f;
    field_clip(cx,dx,&lo,&hi);
    field_clip(cy,dy,&lo,&hi);
    float t = lo + (hi-lo)*(float)key*(1.0f/(F_KEYS-1));
    *x = fm_clampf(cx+t*dx,0.0f,1.0f);
    *y = fm_clampf(cy+t*dy,0.0f,1.0f);
}

static float field_dist2(const FieldCell *g, float x, float y)
{
    x -= g->x;
    y -= g->y;
    return x*x + y*y;
}

int field_keycell(const Field *f, const FieldParams *p, int key)
{
    float x,y,near2 = 3.0f;
    int nearest = 0;
    field_point(p,key,&x,&y);
    for (int i = 0; i < F_COUNT; i++) {
        float d = field_dist2(&f->cell[i],x,y);
        if (d < near2) { nearest = i; near2 = d; }
    }
    return nearest;
}

static void field_play(Field *f, const FieldParams *p, const unsigned char *keys)
{
    unsigned down = 0;
    float radius = .055f + .002f*(float)p->width;
    float inv_r2 = 1.0f/(radius*radius);
    for (int k = 0; k < F_KEYS; k++) {
        if (!keys[k]) continue;
        unsigned bit = 1u << k;
        down |= bit;
        int onset = !(f->down & bit), nearest = 0;
        float x,y,near2 = 3.0f;
        field_point(p,k,&x,&y);
        float strength = (float)keys[k]*(float)p->pressure*(1.0f/12700.0f);
        float imprint = strength*(onset ? .28f : .022f);
        for (int i = 0; i < F_COUNT; i++) {
            FieldCell *g = &f->cell[i];
            float d = field_dist2(g,x,y);
            if (d < near2) { nearest = i; near2 = d; }
            float shape = 1.0f - d*inv_r2;
            if (shape > 0) g->stress += imprint*shape*shape;
        }
        FieldCell *g = &f->cell[nearest];
        if (onset) {
            /* Even a light press should speak. Simultaneous keys over the
             * same tiny patch cause one failure, not duplicate triggers. */
            g->tap = fm_maxf(g->tap,.18f+.82f*strength);
        } else g->stress += strength*.013f;
    }
    f->down = down;
}

int field_step(Field *f, const FieldParams *p, const unsigned char keys[F_KEYS],
               FieldHit *out, int cap)
{
    if (p->direction != f->direction) field_orient(f,p->direction);
    field_play(f,p,keys);
    /* 20 ms exponential relaxation, second-order expansion over a small
     * bounded step. No per-cell transcendental calls in a steady tick. */
    float load = .101f*.02f*.01f*(float)p->load;
    float creep = (float)p->creep*.01f, k = .003f*creep*creep;
    float decay = 1.0f - k*(1.0f-.5f*k);
    float healing = (float)p->healing*.01f, h = .02f*(.018f+.97f*healing*healing);
    float memory = 1.0f - h*(1.0f-.5f*h);
    float transfer = .0089f*(float)p->coupling;
    float sum = 0.0f, flow = 0.0f;
    int count = 0, priority = 0, ruptures = 0;
    float *arrival = f->arrival[f->cursor];

    for (int i = 0; i < F_COUNT; i++) {
        FieldCell *g = &f->cell[i];
        g->flash *= .875f;
        if (g->flash < .001f) g->flash = 0;
        for (int j = 0; j < g->n; j++) {
            float a = g->trace[j]*.9986f;
            g->trace[j] = a > .001f ? a : 0;
        }
        g->weak *= memory;
        if (g->weak < .00001f) g->weak = 0;
        g->stress += arrival[i];
        arrival[i] = 0;
        g->stress = g->stress*decay + load*(1.0f-.5f*k)*g->loading;
        float strength = g->strength*(1.0f-g->weak);
        if (g->stress >= strength || g->tap > 0) {
            float drop = fm_minf(1.4f,fm_maxf(g->stress,strength)-.12f);
            float energy = fm_minf(1.0f,.82f*drop);
            if (g->tap > 0) energy = .28f*energy + .72f*g->tap;
            /* A player's strike takes priority even during an avalanche. */
            if (count < cap || (g->tap > 0 && priority < cap)) {
                int at = count < cap ? count++ : cap-1;
                if (g->tap > 0) {
                    if (priority < at) out[at] = out[priority];
                    at = priority++;
                }
                out[at].id = i;
                out[at].direct = g->tap > 0;
                out[at].energy = energy;
            }
            ruptures++;
            g->tap = 0;
            g->flash = 1;
            g->weak = .25f;
            g->stress = .12f;
            strength = g->strength*.75f;
            for (int j = 0; j < g->n; j++) {
                int t = (f->cursor + g->delay[j]) % F_DELAY;
                float packet = drop*transfer*g->weight[j];
                f->arrival[t][g->neighbor[j]] += packet;
                g->trace[j] = fm_minf(1.0f,g->trace[j]+2.4f*packet);
            }
        }
        g->value = g->stress/strength;
        sum += g->value;
        flow += g->stress;
    }
    f->cursor = (f->cursor+1) % F_DELAY;
    f->stress = sum*(1.0f/F_COUNT);
    f->flow = fm_minf(1.0f,flow*(2.5f/F_COUNT)*creep*creep);
    f->activity = fm_minf(1.0f,.972f*f->activity+.084f*(float)ruptures);
    if (f->activity < .00001f) f->activity = 0;
    return count;
}
