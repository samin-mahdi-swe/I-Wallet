-- Category Budget Management
BEGIN;

CREATE TABLE public."categoryBudgets" (

    user_id BIGINT NOT NULL,

    category_id BIGINT NOT NULL,

    type VARCHAR(10) NOT NULL
        DEFAULT 'expense'
        CHECK (type = 'expense'),

    "monthStart" DATE NOT NULL
        CHECK (EXTRACT(DAY FROM "monthStart") = 1),

    "limitPoisha" BIGINT NOT NULL
        CHECK ("limitPoisha" BETWEEN 1 AND 99999999999999),

    PRIMARY KEY (
        user_id,
        "monthStart",
        category_id
    ),

    FOREIGN KEY (
        category_id,
        user_id,
        type
    )

    REFERENCES public.categories (
        category_id,
        user_id,
        type
    )

    ON DELETE RESTRICT
);

-- Application permissions

GRANT SELECT, INSERT, UPDATE ("limitPoisha"), DELETE
ON public."categoryBudgets" TO iwallet_app;

COMMIT;