-- I-Wallet Custom Category Management

BEGIN;

CREATE VIEW public.customCategories AS
SELECT category_id, user_id, name, type
FROM public.categories
WHERE is_default = FALSE
WITH CHECK OPTION;


GRANT SELECT, UPDATE (name), DELETE
ON public.customCategories TO iwallet_app;

COMMIT;