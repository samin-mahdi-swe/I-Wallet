BEGIN;

CREATE TABLE public.users (
    user_id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,

    name VARCHAR(120) NOT NULL
        CHECK (name ~ '[^[:space:]]'),

    username VARCHAR(60) NOT NULL
        CHECK (username ~ '^[A-Za-z0-9_]{3,60}$'),

    password_hash TEXT NOT NULL
        CHECK (password_hash <> ''),

    created_at TIMESTAMPTZ NOT NULL
        DEFAULT CURRENT_TIMESTAMP
);

CREATE UNIQUE INDEX users_username_ci_uq
ON public.users (LOWER(username));

GRANT SELECT, INSERT (name, username, password_hash)
ON public.users TO iwallet_app;

COMMIT;