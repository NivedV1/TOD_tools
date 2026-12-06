#include "DumpTable.h"

std::vector<DumpTableDescription*>  DumpTable;

DumpTableDescription::Column::~Column()
{
    MESSAGE_CLASS_DESTROYED(Column);
}

DumpTableDescription::IntegerColumn::IntegerColumn()
{
    MESSAGE_CLASS_CREATED(IntegerColumn);
}

DumpTableDescription::IntegerColumn::~IntegerColumn()
{
    MESSAGE_CLASS_DESTROYED(IntegerColumn);
}

DumpTableDescription::StringColumn::StringColumn()
{
    MESSAGE_CLASS_CREATED(StringColumn);
}

DumpTableDescription::StringColumn::~StringColumn()
{
    MESSAGE_CLASS_DESTROYED(StringColumn);
}

DumpTableDescription::DumpTableDescription()
{
    MESSAGE_CLASS_CREATED(DumpTableDescription);

    m_NumRows = 0;
}

DumpTableDescription::DumpTableDescription(const char* const s)
{
    MESSAGE_CLASS_CREATED(DumpTableDescription);

    (void)s;
    m_NumRows = 0;
}

int DumpTableDescription::AddIntegerColumn(const char* const columnname, const char* const a2, const int a3, const char a4, const int a5)
{
    IntegerColumn* intclmn = new IntegerColumn;
    intclmn->field_2C = a3;
    intclmn->field_34 = a4;
    intclmn->m_ColumnName = columnname;
    intclmn->m_Type = TYPE_INTEGER;
    intclmn->field_30 = a5;
    intclmn->field_1C = a2;

    m_Columns.push_back(intclmn);

    return m_Columns.size() - 1;
}

int DumpTableDescription::AddNumberColumn(const char* const columnname, const char* const a2, const int a3, const int a4, const int a5)
{
    IntegerColumn* intclmn = new IntegerColumn;
    intclmn->field_2C = a3;
    intclmn->field_34 = a4;
    intclmn->m_ColumnName = columnname;
    intclmn->m_Type = TYPE_NUMBER;
    intclmn->field_30 = a5;
    intclmn->field_1C = a2;

    m_Columns.push_back(intclmn);

    return m_Columns.size() - 1;
}

int DumpTableDescription::AddStringColumn(const char* const columnname, const char* const a2, const int a3, const int a4)
{
    StringColumn* strclmn = new StringColumn;
    strclmn->field_2C = a3;
    strclmn->m_ColumnName = columnname;
    strclmn->m_Type = TYPE_STRING;
    strclmn->field_30 = a4;
    strclmn->field_1C = a2;

    m_Columns.push_back(strclmn);

    return m_Columns.size() - 1;
}

void DumpTableDescription::SetNumRows(const int rows)
{
    m_NumRows = rows;

    if (!m_Columns.size())
        return;

    for (std::vector<Column*>::iterator it = m_Columns.begin(); it != m_Columns.end(); ++it)
    {
        switch ((*it)->m_Type)
        {
        case TYPE_INTEGER:
            ((IntegerColumn*)(*it))->m_Values.push_back(-1);
            break;
        case TYPE_NUMBER:
            ((IntegerColumn*)(*it))->m_Values.push_back((int)-1.f);
            break;
        case TYPE_STRING:
            ((StringColumn*)(*it))->m_Values.push_back("n/a");
            break;
        }
    }
}

void DumpTableDescription::SetIntegerValue(const int rowindex, const int columnindex, const int val)
{
    ((IntegerColumn*)m_Columns[columnindex])->m_Values[rowindex] = val;
}

void DumpTableDescription::SetNumberValue(const int rowindex, const int columnindex, const float val)
{
    ((IntegerColumn*)m_Columns[columnindex])->m_Values[rowindex] = (int)val;
}

void DumpTableDescription::SetStringValue(const int rowindex, const int columnindex, const char* str)
{
    ((StringColumn*)m_Columns[columnindex])->m_Values[rowindex] = str;
}

void DumpTableDescription::DumpContents(String& outstr, const int a2, const int a3, const int a4, const int a5)
{
    (void)a4;
    (void)a5;

    String buffer;
    bool firstColumn = true;

    for (std::vector<Column*>::const_iterator it = m_Columns.begin(); it != m_Columns.end(); ++it)
    {
        Column* column = *it;
        if (!column->m_IsVisible)
            continue;

        if (!firstColumn)
            buffer.Append(";");
        firstColumn = false;

        char field[256];
        const int width = column->field_2C > 0 && column->field_2C < 250 ? column->field_2C : 0;
        snprintf(field, sizeof(field), "%-*s", width, column->m_ColumnName.m_Str);
        buffer.Append(field);
    }

    outstr.Append(buffer.m_Str);
    outstr.Append("\n");

    const int firstRow = a2 > 0 ? a2 : 0;
    const int lastRow = a3 >= 0 && (unsigned int)a3 < m_NumRows ? a3 : (int)m_NumRows;

    for (int row = firstRow; row < lastRow; ++row)
    {
        buffer.Clear();
        firstColumn = true;

        for (std::vector<Column*>::const_iterator it = m_Columns.begin(); it != m_Columns.end(); ++it)
        {
            Column* column = *it;
            if (!column->m_IsVisible)
                continue;

            if (!firstColumn)
                buffer.Append(";");
            firstColumn = false;

            char value[256];
            switch (column->m_Type)
            {
            case TYPE_STRING:
            {
                const std::vector<String>& values = ((StringColumn*)column)->m_Values;
                snprintf(value, sizeof(value), "%s", row < (int)values.size() ? values[row].m_Str : "n/a");
                break;
            }
            case TYPE_NUMBER:
            case TYPE_INTEGER:
            default:
            {
                const std::vector<int>& values = ((IntegerColumn*)column)->m_Values;
                snprintf(value, sizeof(value), "%d", row < (int)values.size() ? values[row] : -1);
                break;
            }
            }

            const int width = column->field_2C > 0 && column->field_2C < 250 ? column->field_2C : 0;
            char field[256];
            snprintf(field, sizeof(field), "%-*s", width, value);
            buffer.Append(field);
        }

        outstr.Append(buffer.m_Str);
        outstr.Append("\n");
    }
}