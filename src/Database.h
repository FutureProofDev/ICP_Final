#pragma once

#using <System.dll>
#using <System.Data.dll>

using namespace System;
using namespace System::Data;
using namespace System::Text;
using namespace System::Text::RegularExpressions;
using namespace MySqlConnector;

namespace UARMS {

    public ref class Database {
    private:
        MySqlConnection^ connection;
        MySqlTransaction^ transaction;

        MySqlCommand^ Command(String^ sql, array<Object^>^ values) {
            MySqlCommand^ command = connection->CreateCommand();

            try {
                command->CommandText = sql;
                command->CommandTimeout = 30;

                if (transaction != nullptr)
                    command->Transaction = transaction;

                if (values != nullptr) {
                    for (int i = 0; i < values->Length; ++i) {
                        Object^ value = values[i];

                        if (value == nullptr)
                            value = DBNull::Value;

                        command->Parameters->AddWithValue(
                            "@p" + Convert::ToString(i), value
                        );
                    }
                }

                return command;
            }
            catch (Exception^) {
                delete command;
                throw;
            }
        }

    public:
        Database(String^ connectionString) {
            connection = gcnew MySqlConnection(connectionString);
            transaction = nullptr;

            try {
                connection->Open();

                Execute(
                    "SET SESSION TRANSACTION ISOLATION LEVEL READ COMMITTED",
                    gcnew array<Object^>(0)
                );
            }
            catch (Exception^) {
                delete connection;
                throw;
            }
        }

        ~Database() {
            try {
                Rollback();
            }
            finally {
                delete connection;
            }
        }

        DataTable^ Query(String^ sql, array<Object^>^ values) {
            MySqlCommand^ command = Command(sql, values);
            MySqlDataAdapter^ adapter = nullptr;

            try {
                adapter = gcnew MySqlDataAdapter(command);

                DataTable^ result = gcnew DataTable();
                adapter->Fill(result);

                return result;
            }
            finally {
                if (adapter != nullptr)
                    delete adapter;

                delete command;
            }
        }

        int Execute(String^ sql, array<Object^>^ values) {
            MySqlCommand^ command = Command(sql, values);

            try {
                return command->ExecuteNonQuery();
            }
            finally {
                delete command;
            }
        }

        void Begin() {
            if (transaction != nullptr)
                throw gcnew InvalidOperationException(
                    "A transaction is already open."
                );

            transaction = connection->BeginTransaction(
                IsolationLevel::ReadCommitted
            );
        }

        void Commit() {
            if (transaction == nullptr)
                throw gcnew InvalidOperationException(
                    "No transaction is open."
                );

            transaction->Commit();
            delete transaction;
            transaction = nullptr;
        }

        void Rollback() {
            if (transaction != nullptr) {
                try {
                    transaction->Rollback();
                }
                finally {
                    delete transaction;
                    transaction = nullptr;
                }
            }
        }
    };

}
