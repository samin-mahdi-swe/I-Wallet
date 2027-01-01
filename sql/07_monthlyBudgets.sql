-- Monthly Budget Management
BEGIN;

CREATE TABLE public."monthlyBudgets" (

    user_id BIGINT NOT NULL
        REFERENCES public.users(user_id)
        ON DELETE CASCADE,

    "monthStart" DATE NOT NULL
        CHECK (EXTRACT(DAY FROM "monthStart") = 1),

    "limitPoisha" BIGINT NOT NULL
        CHECK ("limitPoisha" BETWEEN 1 AND 99999999999999),

    PRIMARY KEY (user_id, "monthStart")
);

-- Application permissions

GRANT SELECT, INSERT, UPDATE ("limitPoisha")
ON public."monthlyBudgets" TO iwallet_app;

COMMIT;