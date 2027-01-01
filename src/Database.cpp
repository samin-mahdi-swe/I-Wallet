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

QueryResult Database::execute(
    const string& sql,
    const vector<string>& params
){
    if(!isConnected() || params.size() > 65535){
        return QueryResult(nullptr, PQclear);
    }

    vector<const char*> values;

    for(const string& param : params){
        if(param.find('\0') != string::npos){
            return QueryResult(nullptr, PQclear);
        }

        values.push_back(param.c_str());
    }

    PGresult* result = PQexecParams(
        connection,
        sql.c_str(),
        static_cast<int>(values.size()),
        nullptr,
        values.data(),
        nullptr,
        nullptr,
        0
    );

    return QueryResult(result, PQclear);
}