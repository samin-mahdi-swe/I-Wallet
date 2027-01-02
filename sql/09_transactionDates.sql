-- Custom Transaction Date Permissions
BEGIN;

GRANT INSERT ("transactionDate"),UPDATE ("transactionDate")

ON public.transactions TO iwallet_app;

COMMIT;