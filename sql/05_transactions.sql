-- I-Wallet Transaction Management

BEGIN;

-- Create transactions table

CREATE TABLE public.transactions (
    "transactionId" BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,

    user_id BIGINT NOT NULL,

    category_id BIGINT NOT NULL,

    type VARCHAR(10) NOT NULL
        CHECK (type IN ('income', 'expense')),

    "amountPoisha" BIGINT NOT NULL
        CHECK ("amountPoisha" BETWEEN 1 AND 99999999999999),

    "transactionDate" DATE NOT NULL DEFAULT CURRENT_DATE,

    description VARCHAR(200),

    -- Ensure the category belongs to the correct user and type

    FOREIGN KEY (category_id, user_id, type)
        REFERENCES public.categories (category_id, user_id, type)
        ON DELETE RESTRICT
);

-- Improve transaction history query performance

CREATE INDEX "transactionHistoryIndex"
ON public.transactions (
    user_id,
    "transactionDate" DESC,
    "transactionId" DESC
);

-- Application permissions

GRANT SELECT, INSERT (
    user_id,
    category_id,
    type,
    "amountPoisha",
    description
)
ON public.transactions TO iwallet_app;

COMMIT;