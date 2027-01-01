--Transaction Update and Delete Permissions

GRANT UPDATE (
    "amountPoisha",
    category_id,
    description
), DELETE

ON public.transactions TO iwallet_app;