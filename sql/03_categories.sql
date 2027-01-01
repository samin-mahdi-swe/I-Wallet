-- I-Wallet Category Management

BEGIN;

-- Create categories table

CREATE TABLE public.categories (
    category_id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,

    user_id BIGINT NOT NULL
        REFERENCES public.users(user_id)
        ON DELETE CASCADE,

    name VARCHAR(80) NOT NULL
        CHECK (name ~ '[^[:space:]]'),

    type VARCHAR(10) NOT NULL
        CHECK (type IN ('income', 'expense')),

    is_default BOOLEAN NOT NULL DEFAULT FALSE,

    UNIQUE (category_id, user_id, type)
);

-- Prevent duplicate category names for the same user and type

CREATE UNIQUE INDEX categories_name_uq
ON public.categories (user_id, type, lower(btrim(name)));

-- Define default categories

CREATE VIEW public.default_categories (name, type) AS
VALUES
    ('Salary', 'income'),
    ('Allowance', 'income'),
    ('Freelance', 'income'),
    ('Business', 'income'),
    ('Other Income', 'income'),

    ('Food', 'expense'),
    ('Transportation', 'expense'),
    ('Education', 'expense'),
    ('Housing', 'expense'),
    ('Healthcare', 'expense'),
    ('Utilities', 'expense'),
    ('Shopping', 'expense'),
    ('Entertainment', 'expense'),
    ('Other Expenses', 'expense');

-- Application permissions

GRANT SELECT ON public.default_categories TO iwallet_app;

GRANT SELECT, INSERT (user_id, name, type, is_default)
ON public.categories TO iwallet_app;

-- Function to create default categories for new users

CREATE FUNCTION public.add_default_categories()
RETURNS trigger
LANGUAGE plpgsql
AS $$
BEGIN
    INSERT INTO public.categories (
        user_id,
        name,
        type,
        is_default
    )
    SELECT NEW.user_id, d.name, d.type, TRUE
    FROM public.default_categories AS d;

    RETURN NEW;
END;
$$;

-- Automatically create categories after registration

CREATE TRIGGER users_add_categories
AFTER INSERT ON public.users
FOR EACH ROW
EXECUTE FUNCTION public.add_default_categories();

-- Add default categories for existing users

INSERT INTO public.categories (
    user_id,
    name,
    type,
    is_default
)
SELECT u.user_id, d.name, d.type, TRUE
FROM public.users AS u
CROSS JOIN public.default_categories AS d;

COMMIT;