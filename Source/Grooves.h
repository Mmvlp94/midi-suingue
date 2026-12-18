#pragma once

// Cada groove cobre 2 tempos (8 semicolcheias), como um compasso 2/4.
// timing: atraso de cada semicolcheia, em fracao de semicolcheia (0.10 = 10% de uma semicolcheia).
// accent: multiplicador de velocity de cada semicolcheia.
// Valores sao pontos de partida artisticos, para ajustar de ouvido.

struct Groove
{
    const char* name;
    float timing[8];
    float accent[8];
};

static const Groove kGrooves[] =
{
    { "Samba",
      { 0.00f, 0.10f, 0.04f, 0.16f,   0.00f, 0.10f, 0.04f, 0.16f },
      { 1.00f, 0.70f, 0.85f, 0.95f,   1.15f, 0.70f, 0.85f, 0.95f } },

    { "Pagode",
      { 0.00f, 0.14f, 0.06f, 0.20f,   0.00f, 0.14f, 0.06f, 0.20f },
      { 1.00f, 0.65f, 0.80f, 0.90f,   1.10f, 0.65f, 0.80f, 0.92f } },

    { "Bossa Nova",
      { 0.00f, 0.06f, 0.02f, 0.08f,   0.00f, 0.06f, 0.02f, 0.08f },
      { 1.00f, 0.80f, 0.90f, 0.85f,   1.00f, 0.80f, 0.90f, 0.85f } },

    { "Funk Carioca",
      { 0.00f, 0.08f, 0.03f, 0.12f,   0.00f, 0.08f, 0.03f, 0.12f },
      { 1.15f, 0.70f, 0.75f, 1.10f,   0.75f, 0.70f, 1.10f, 0.75f } },

    { "Brega Funk",
      { 0.00f, 0.22f, 0.00f, 0.22f,   0.00f, 0.22f, 0.00f, 0.22f },
      { 1.10f, 0.70f, 0.90f, 0.80f,   1.10f, 0.70f, 0.90f, 1.00f } },

    { "Piseiro",
      { 0.00f, 0.04f, 0.10f, 0.04f,   0.00f, 0.04f, 0.10f, 0.04f },
      { 1.10f, 0.70f, 1.05f, 0.70f,   1.10f, 0.70f, 1.05f, 0.70f } },

    { "Forro / Baiao",
      { 0.00f, 0.05f, 0.03f, 0.10f,   0.00f, 0.05f, 0.03f, 0.10f },
      { 1.15f, 0.70f, 0.80f, 1.05f,   1.10f, 0.70f, 0.85f, 0.80f } },

    { "Axe",
      { 0.00f, 0.06f, 0.04f, 0.12f,   0.00f, 0.06f, 0.04f, 0.12f },
      { 1.10f, 0.75f, 0.90f, 0.85f,   1.10f, 0.75f, 0.95f, 0.85f } },
};

static constexpr int kNumGrooves = (int) (sizeof (kGrooves) / sizeof (kGrooves[0]));
