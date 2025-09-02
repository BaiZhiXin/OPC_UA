#ifndef OPCCLASS_H
#define OPCCLASS_H

#include "open62541.h"
#include <QObject>
#include <QDateTime>
#include <QTimeZone>
#include <QDebug>
#include <QVariant>
#include <QUuid>
#include <QString>
#include <QTimer>
// #include <QtConcurrent/QtConcurrent>
// #include <QFuture>

class OPC{
public:

    enum NodeIdType {
        Numeric,
        String,
        Guid,  // 如果需要处理GUID类型的节点ID，还需进一步实现
        ByteString  // 同上，处理ByteString类型的节点ID
    };

    struct NodeInfo{
        quint16 nsIndex;
        QString identifier;
        NodeIdType nodeType;
    };

    enum DataType{
        BOOLEAN = 0,
        SBYTE = 1,
        BYTE = 2,
        INT16 = 3,
        UINT16 = 4,
        INT32 = 5,
        UINT32 = 6,
        INT64 = 7,
        UINT64 = 8,
        FLOAT = 9,
        DOUBLE = 10,
        STRING = 11,
        DATETIME = 12,
        GUID = 13,
        BYTESTRING = 14,
        XMLELEMENT = 15,
        NODEID = 16,
        EXPANDEDNODEID = 17,
        STATUSCODE = 18,
        QUALIFIEDNAME = 19,
        LOCALIZEDTEXT = 20,
        EXTENSIONOBJECT = 21,
        DATAVALUE = 22,
        VARIANT = 23,
        DIAGNOSTICINFO = 24,
        DECIMAL = 25,
        ENUM = 26,
        STRUCTURE = 27,
        OPTSTRUCT = 28,
        UNION = 29,
        BITFIELDCLUSTER = 30,
        NOTYPE = 31
    };

    static UA_Guid stringToGuid(const QString &guidStr);

    static QString guidToString(UA_Guid guid);

    static QString convertUAStringToQString(UA_String& uaString){
        return QString::fromUtf8((char*)uaString.data, uaString.length);
    }

    static QString convertUAByteStringToQString(UA_ByteString& uaByteString){
        return QString::fromUtf8(QByteArray::fromHex(QByteArray((char*)uaByteString.data, uaByteString.length)));
    }

    static QString convertUAGuidToQString(UA_Guid& uaGuid){
        return QString("{%1-%2-%3-%4%5-%6%7%8%9%10%11}").arg(
                uaGuid.data1, 8, 16, QLatin1Char('0')).arg(
                uaGuid.data2, 4, 16, QLatin1Char('0')).arg(
                uaGuid.data3, 4, 16, QLatin1Char('0')).arg(
                uaGuid.data4[0], 2, 16, QLatin1Char('0')).arg(
                uaGuid.data4[1], 2, 16, QLatin1Char('0')).arg(
                uaGuid.data4[2], 2, 16, QLatin1Char('0')).arg(
                uaGuid.data4[3], 2, 16, QLatin1Char('0')).arg(
                uaGuid.data4[4], 2, 16, QLatin1Char('0')).arg(
                uaGuid.data4[5], 2, 16, QLatin1Char('0')).arg(
                uaGuid.data4[6], 2, 16, QLatin1Char('0')).arg(
                uaGuid.data4[7], 2, 16, QLatin1Char('0'));
    }

    // 泛化模板
    template<typename T>
    static T convertVariantToType(const UA_Variant& value) {
        return *static_cast<T*>(value.data);
    }

    template<typename T>
    static UA_Variant convertTypeToVariant(const T& value, const quint32 dataType){   // 复制一份数据
        UA_Variant uaVariant;
        UA_Variant_init(&uaVariant);
        UA_Variant_setScalarCopy(&uaVariant, &value, &UA_TYPES[dataType]);
        return uaVariant;
    }

};

class OPCUACli : public QObject, public OPC
{
    Q_OBJECT
public:
    OPCUACli();
    ~OPCUACli();

private:
    UA_Client *client = nullptr;
    std::map<quint32, QVector<quint32>> subscriptionMap;
    quint32 maxMonitorOnSubscripiton = 50;
    QTimer* timer = nullptr;
    double m_samplingInterval = 500;

    std::map<QString, quint32[2]> nodeIdToSubAndMonMap;    // 监视id映射节点id


private slots:
    quint32 addSubscription();

    quint32 addMonitor(UA_NodeId& nodeId, std::function<void (QVariant)> callback, quint32 subId);
    quint32 addMonitor(UA_NodeId& nodeId, std::function<void (UA_Variant)> callback, quint32 subId);

    quint32 getMonitorCount(quint32 subId);

    void addMonIdToSubMap(quint32 subId, quint32 monId);

    void addSubMonIdToNodeMap(QString& nodeId, quint32 subId, quint32 monId);

    quint32 getSubIdByMonId(quint32 monId);

    quint32 getUsableSub();

    quint32 getMonIdByNodeId(QString& nodeId);

    quint32 getSubIdByNodeId(QString &nodeId);

    QString convertNodeIdToString(UA_NodeId& nodeId);

    // QString getOneNodeIdKeyBySubId(quint32 subId);

    // void deleteMonitor(QString& nodeIdString);

    // bool deleteSubscription(quint32 subId);

signals:
    void errorOccur(QString msg);
    void asyncResult(void *value);


public:
    int connectToOPCServer(QString url);

    void disconnectFromServer();

    // browser server
    void browserServer();

    void setMaxMonitorOnSubscription(quint32 value);

    bool subscribeToNodeInfo(const uint16_t nsIndex, const QString& identifier, const NodeIdType nodeType, std::function<void(QVariant)> callback, double samplingInterval=-1);
    bool subscribeToNodeInfo(const uint16_t nsIndex, const QString& identifier, const NodeIdType nodeType, std::function<void(UA_Variant)> callback, double samplingInterval=-1);

    bool subscribeToNodeId(UA_NodeId& nodeId, std::function<void(QVariant)> callback, double samplingInterval=-1);
    bool subscribeToNodeId(UA_NodeId& nodeId, std::function<void(UA_Variant)> callback, double samplingInterval=-1);

    void deleteNodeIds(QVector<UA_NodeId>& nodes);

    void deleteMonitor(const uint16_t nsIndex, const QString& identifier, const NodeIdType nodeType);
    void deleteMonitorByNodeId(UA_NodeId& nodeId);

    void setSubMonSamplingInterval(double samplingInterval);

    // 默认参数遍历所有节点
    void browseNodeRecursive(QVector<UA_NodeId>& nodesTank, qint32 nsIndexLimit=-1,
                             QVector<UA_NodeClass> nodeClassGroup={}
                             ,UA_NodeId rootNode=UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER));

    // read value   多线程不兼容  cli.readValue<T>(p1, p2, p3);
    template<typename T>
    T readValue(const uint16_t nsIndex, const QString& identifier, const NodeIdType nodeType, const DataType dataType=NOTYPE){
        if(!client){
            emit errorOccur("client is null.");
            qDebug() << "client is null.";
            return T();
        }

        UA_NodeId nodeId = setNodeId(nsIndex, identifier, nodeType);

        UA_Variant value;
        UA_Variant_init(&value);
        T result{};

        if(UA_Client_readValueAttribute(client, nodeId, &value) == UA_STATUSCODE_GOOD){ // 读取数据
            if(dataType == NOTYPE || UA_Variant_hasScalarType(&value, &UA_TYPES[dataType])){
                result = convertVariantToType<T>(value);
            }else{
                qDebug() << "Type mismatch or not a scalar type.";
            }
        }else{
            qDebug() << "Failed to read the value.";
        }

        UA_NodeId_clear(&nodeId);
        UA_Variant_clear(&value);
        return result;
    }
    // UA_Variant类型
    UA_Variant readValue(const uint16_t nsIndex, const QString& identifier, const NodeIdType nodeType, const DataType dataType=NOTYPE);

    // write value  Qt类型
    template<typename T>
    bool writeValue(const uint16_t nsIndex, const QString& identifier, const NodeIdType nodeType, const DataType dataType, const T& value) {
        if (!client) {
            qDebug() << "Client is null.";
            emit errorOccur("Client is null.");
            return false;
        }

        UA_NodeId nodeId = setNodeId(nsIndex, identifier, nodeType);

        UA_Variant uaValue = convertTypeToVariant(value, dataType);

        UA_StatusCode status = UA_Client_writeValueAttribute(client, nodeId, &uaValue);

        UA_NodeId_clear(&nodeId);
        UA_Variant_clear(&uaValue);

        if (status != UA_STATUSCODE_GOOD) {
            qDebug() << "Failed to write the value.";
            emit errorOccur("Failed to write the value.");
            return false;
        }

        return true;
    }
    // UA_Variant类型
    bool writeValue(const uint16_t nsIndex, const QString& identifier, const NodeIdType nodeType, UA_Variant& value);

    template<typename T>
    struct userDataPack{
        std::function<void(T, bool)> callback;
        DataType dataType;
        quint32 requestId;

        userDataPack(std::function<void(T, bool)> a, DataType b, quint32 c)
            :callback(a), dataType(b), requestId(c){}
        ~userDataPack(){
        }
    };

    // read value by async  Qt类型
    template<typename T>
    void readValueAsync(uint16_t nsIndex, const QString& identifier, NodeIdType nodeType, std::function<void(T, bool)> callback, const DataType dataType=NOTYPE, quint32 requestId=0){
        if(!client){
            emit errorOccur("client is null.");
            qDebug() << "client is null.";
            return ;
        }

        UA_NodeId nodeId = setNodeId(nsIndex, identifier, nodeType);

        userDataPack<T>* userdata = new userDataPack<T>(callback, dataType, requestId);

        UA_Client_readValueAttribute_async(client, nodeId, asyncCallBack, userdata, &requestId);

        UA_NodeId_clear(&nodeId);
    }
    // UA_Variant类型
    void readValueAsync(uint16_t nsIndex, const QString& identifier, NodeIdType nodeType, std::function<void(UA_Variant, bool)> callback, quint32 requestId=0);



private slots:

    UA_NodeId setNodeId(uint16_t nsIndex, QString identifier, NodeIdType nodeType);

    void startLoop();

    void stopLoop();

    void loopEvents();


    // call back
    static void asyncCallBack(UA_Client *client, void *userdata, UA_UInt32 requestId, UA_StatusCode status, UA_DataValue *value);
    static void asyncCallBackNoHandle(UA_Client *client, void *userdata, UA_UInt32 requestId, UA_StatusCode status, UA_DataValue *value);

    static void monitoredItemChanged(UA_Client *client, UA_UInt32 subId, void *subContext,
                                             UA_UInt32 monId, void *monContext,
                                             UA_DataValue *value);
    static void monitoredItemChangedNoHandle(UA_Client *client, UA_UInt32 subId, void *subContext, UA_UInt32 monId, void *monContext, UA_DataValue *value);

    static void deleteMonitoredItemCallback(UA_Client *client, UA_UInt32 subId, void *subContext, UA_UInt32 monId, void *monContext);
};

// 特化QString
template<>
inline QString OPC::convertVariantToType(const UA_Variant& value){
    UA_String* ua_string = static_cast<UA_String*>(value.data);
    if (ua_string && ua_string->data) {
        return QString::fromUtf8((char*)ua_string->data, ua_string->length);
    }
    return QString();
}

// 特化日期时间
template<>
inline QDateTime OPC::convertVariantToType(const UA_Variant& value){
    UA_DateTime dateTime = *static_cast<UA_DateTime*>(value.data);
    // 将 DateTime 转换为更容易理解的格式
    UA_DateTimeStruct dts = UA_DateTime_toStruct(dateTime);
    return QDateTime(QDate(dts.year, dts.month, dts.day), QTime(dts.hour, dts.min, dts.sec, dts.milliSec));
}

// 特化GUID
template<>
inline QUuid OPC::convertVariantToType(const UA_Variant& value){
    UA_Guid* guid = static_cast<UA_Guid*>(value.data);
    return QUuid(guid->data1, guid->data2, guid->data3,
                 guid->data4[0], guid->data4[1], guid->data4[2], guid->data4[3],
                 guid->data4[4], guid->data4[5], guid->data4[6], guid->data4[7]);
}

// 特化bytestring
template<>
inline QByteArray OPC::convertVariantToType(const UA_Variant& value){
    UA_ByteString* ua_bytestring = static_cast<UA_ByteString*>(value.data);
    if(ua_bytestring && ua_bytestring->data){
        return QByteArray(reinterpret_cast<const char*>(ua_bytestring->data), (ua_bytestring->length));
    }
    return QByteArray();
}


////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// 特化QString
template<>
inline UA_Variant OPC::convertTypeToVariant(const QString& value, const quint32 dataType){
    UA_Variant uaVariant;
    UA_Variant_init(&uaVariant);

    QByteArray byteArray = value.toUtf8();  // 转换为UTF-8编码的字节数组
    UA_String uaString;
    uaString.length = static_cast<size_t>(byteArray.size());
    uaString.data = reinterpret_cast<UA_Byte*>(byteArray.data());

    // 使用 UA_Variant_setScalarCopy 来复制数据到 uaVariant
    if (UA_Variant_setScalarCopy(&uaVariant, &uaString, &UA_TYPES[dataType]) != UA_STATUSCODE_GOOD) {
        qDebug() << "Failed to set UA_Variant.";
        UA_Variant_clear(&uaVariant);  // 确保在失败时清理 uaVariant
    }

    return uaVariant;
}

// 特化QDateTime
template<>
inline UA_Variant OPC::convertTypeToVariant(const QDateTime& value, const quint32 dataType){
    UA_Variant uaVariant;
    UA_Variant_init(&uaVariant);

    UA_DateTime UADateTime;
    UA_DateTime_init(&UADateTime);

    // 计算从1970年到1601年的100纳秒总数
    static const quint64 epochDiff = 116444736000000000ULL;

    // 获取从1970年1月1日UTC以来的毫秒数
    quint64 msecsSinceEpoch = value.toMSecsSinceEpoch();

    // 转换毫秒到100纳秒间隔
    UADateTime = msecsSinceEpoch * 10000;

    // 添加时间原点差异
    UADateTime += epochDiff;

    UA_Variant_setScalarCopy(&uaVariant, &UADateTime, &UA_TYPES[dataType]);
    // UA_DateTime_clear(&UADateTime);

    return uaVariant;
}

// 特化QUuid
template<>
inline UA_Variant OPC::convertTypeToVariant(const QUuid& value, const quint32 dataType){
    UA_Variant uaVariant;
    UA_Variant_init(&uaVariant);

    UA_Guid UAGuid;
    UA_Guid_init(&UAGuid);

    UAGuid.data1 = value.data1;
    UAGuid.data2 = value.data2;
    UAGuid.data3 = value.data3;
    // 注意，QUuid 的 data4 是一个 8 字节的无符号字符数组
    memcpy(UAGuid.data4, value.data4, 8);

    UA_Variant_setScalarCopy(&uaVariant, &UAGuid, &UA_TYPES[dataType]);
    // UA_Guid_clear(&UAGuid);

    return uaVariant;
}

// 特化bytestring
template<>
inline UA_Variant OPC::convertTypeToVariant(const QByteArray& value, const quint32 dataType){
    UA_Variant uaVariant;
    UA_Variant_init(&uaVariant);

    UA_ByteString uaByteString;
    UA_ByteString_init(&uaByteString);

    // 直接指向 QByteArray 的数据
    uaByteString.data = reinterpret_cast<UA_Byte*>(const_cast<char*>(value.constData()));
    uaByteString.length = static_cast<size_t>(value.size());

    // 使用 UA_Variant_setScalarCopy 来复制指向的数据到 UA_Variant 中
    UA_Variant_setScalarCopy(&uaVariant, &uaByteString, &UA_TYPES[dataType]);

    // 注意: 这里不需要调用 UA_ByteString_clear，因为我们没有使用动态分配
    return uaVariant;
}


#endif // OPCCLASS_H


