CREATE TABLE IF NOT EXISTS pomiar (
    id        INTEGER GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    nazwa     TEXT NOT NULL,
    timedate  TIMESTAMPTZ NOT NULL,
    voltage   DOUBLE PRECISION NOT NULL,
    t_okres   DOUBLE PRECISION NOT NULL -- cycle period T = t_imp + interval [ms]
);

CREATE TABLE IF NOT EXISTS dane_pomiarowe (
    id       INTEGER GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    delta_t  DOUBLE PRECISION NOT NULL,
    pom_id   INTEGER NOT NULL REFERENCES pomiar(id) ON DELETE CASCADE,
    l        DOUBLE PRECISION NOT NULL,
    c        DOUBLE PRECISION NOT NULL,
    x        DOUBLE PRECISION NOT NULL
);

CREATE INDEX IF NOT EXISTS idx_dane_pomiarowe_pom_id_delta_t
    ON dane_pomiarowe (pom_id, delta_t);

-- Add exact wide wavelength columns i_350 .. i_850
DO $$
DECLARE
    wl INT;
BEGIN
    FOR wl IN 350..850 LOOP
        EXECUTE format(
            'ALTER TABLE dane_pomiarowe ADD COLUMN IF NOT EXISTS i_%s DOUBLE PRECISION;',
            wl
        );
    END LOOP;
END $$;

-- Seed 3 measurements only if empty
DO $$
DECLARE
    wl INT;
    col_list TEXT := '';
    val_list TEXT := '';
    m_id INT;
    step INT;
    dt DOUBLE PRECISION;
    v_amp DOUBLE PRECISION;
    t_period DOUBLE PRECISION;
    shift_nm DOUBLE PRECISION;
    peak_nm DOUBLE PRECISION;
    intensity DOUBLE PRECISION;
    l_val DOUBLE PRECISION;
    c_val DOUBLE PRECISION;
    x_val DOUBLE PRECISION;
BEGIN
    IF EXISTS (SELECT 1 FROM pomiar) THEN
        RETURN;
    END IF;

    INSERT INTO pomiar (nazwa, timedate, voltage, t_okres) VALUES
        ('Sample A - 5V Pulse (Standard)',   '2026-12-10 10:15:00+01',  5.0, 400.0),
        ('Sample A - 10V High Field',        '2026-12-10 11:02:00+01', 10.0, 400.0),
        ('Sample B - 3V Slow Relaxation',    '2026-12-11 14:40:00+01',  3.0, 600.0);

    FOR wl IN 350..850 LOOP
        col_list := col_list || format(', i_%s', wl);
    END LOOP;

    FOR m_id, v_amp, t_period IN
        SELECT id, voltage, t_okres FROM pomiar ORDER BY id
    LOOP
        FOR step IN 0..20 LOOP
            dt := (step / 20.0) * t_period;

            -- Pulse window [100 ms, 200 ms]: baseline -> peak shift -> relaxation
            IF dt < 100.0 THEN
                shift_nm := 0.0;
            ELSIF dt <= 200.0 THEN
                shift_nm := (v_amp * 2.2) * (1.0 - exp(-(dt - 100.0) / 18.0));
            ELSE
                shift_nm := (v_amp * 2.2) * exp(-(dt - 200.0) / 70.0);
            END IF;

            peak_nm := 580.0 + shift_nm;
            l_val := 0.0012 + 0.00005 * (shift_nm / 10.0);
            c_val := 4.7e-9 + 0.8e-9 * (shift_nm / 10.0);
            x_val := -33.5 + 1.4 * shift_nm;

            val_list := '';
            FOR wl IN 350..850 LOOP
                intensity := 120.0
                    + 3200.0 * exp(-power(wl - peak_nm, 2) / (2.0 * power(18.0 + shift_nm * 0.25, 2)))
                    + 650.0  * exp(-power(wl - 650.0, 2) / (2.0 * power(45.0, 2)));
                val_list := val_list || format(', %s', round(intensity::numeric, 2));
            END LOOP;

            EXECUTE format(
                'INSERT INTO dane_pomiarowe (delta_t, pom_id, l, c, x%s) VALUES ($1, $2, $3, $4, $5%s)',
                col_list, val_list
            ) USING
                dt,
                m_id,
                (round(l_val::numeric, 7))::double precision,
                (round(c_val::numeric, 12))::double precision,
                (round(x_val::numeric, 3))::double precision;
        END LOOP;
    END LOOP;
END $$;
