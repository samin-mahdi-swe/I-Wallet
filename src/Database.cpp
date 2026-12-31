#include "Database.h"

using namespace std;

Database::Database(const string& settings){
    connection = PQconnectdb(settings.c_str());
}

Database::~Database(){
    if(connection){
        PQfinish(connection);
    }
}

bool Database::isConnected() const{
    return connection && PQstatus(connection) == CONNECTION_OK;
}

string Database::errorMessage() const{
    if(!connection){
        return "Could not allocate a PostgreSQL connection.";
    }

    return PQerrorMessage(connection);
}