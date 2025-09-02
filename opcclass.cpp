#include "opcclass.h"


OPCUACli::OPCUACli()
{
    client = UA_Client_new();   // 添加新实例

    UA_ClientConfig_setDefault(UA_Client_getConfig(client));    // 设置默认配置

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &OPCUACli::loopEvents);

}

OPCUACli::~OPCUACli()
{
    timer->stop();
    timer->deleteLater();
    UA_Client_delete(client);
    client = nullptr;
}


int OPCUACli::connectToOPCServer(QString url)
{
    if(!client){
        qDebug()<<"connect fail.";
        return -1;
    }

    UA_StatusCode status = UA_Client_connect(client, url.toUtf8().constData());  // 向服务端发起连接

    if(status != UA_STATUSCODE_GOOD){
        qDebug() << "connect fail.";
        return -1;  // 连接失败
    }

    nodeIdToSubAndMonMap.clear();
    subscriptionMap.clear();

    startLoop();

    return 0;
}

void OPCUACli::disconnectFromServer()
{
    qDebug() << "disconnect success.";
    if (client) {
        stopLoop();
        UA_Client_disconnect(client);
    }
}

// 浏览节点信息
void OPCUACli::browserServer()
{
    // 浏览请求
    UA_BrowseRequest bReq;
    UA_BrowseRequest_init(&bReq);
    bReq.requestedMaxReferencesPerNode = 0;
    bReq.nodesToBrowse = UA_BrowseDescription_new();
    bReq.nodesToBrowseSize = 1;
    bReq.nodesToBrowse[0].nodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
    bReq.nodesToBrowse[0].resultMask = UA_BROWSERESULTMASK_ALL; // 请求所有信息

    UA_BrowseResponse bResp = UA_Client_Service_browse(client, bReq);

    // 处理浏览结果
    for (size_t i = 0; i < bResp.resultsSize; ++i) {
        for (size_t j = 0; j < bResp.results[i].referencesSize; ++j) {
            UA_ReferenceDescription *ref = &(bResp.results[i].references[j]);
            // 使用 QDebug 打印节点显示名称
            if (ref->displayName.text.length > 0) {
                const char *data = reinterpret_cast<const char *>(ref->displayName.text.data);
                QByteArray byteArr = QByteArray::fromRawData(data, ref->displayName.text.length);
                QString displayName = QString::fromUtf8(byteArr);
                qDebug() << "Node Display Name:" << displayName;
            }
        }
    }

    // 清理
    UA_BrowseRequest_clear(&bReq);
    UA_BrowseResponse_clear(&bResp);
}

// 设置节点信息
UA_NodeId OPCUACli::setNodeId(uint16_t nsIndex, QString identifier, NodeIdType nodeType)
{
    switch(nodeType){

    case Numeric:
        return UA_NODEID_NUMERIC(nsIndex, identifier.toULong());
        break;
    case String:
        return UA_NODEID_STRING_ALLOC(nsIndex, identifier.toUtf8().constData());
        break;
    case Guid:
        return UA_NODEID_GUID(nsIndex, stringToGuid(identifier));
        break;
    case ByteString:
        return UA_NODEID_BYTESTRING_ALLOC(nsIndex, QByteArray::fromHex(identifier.toUtf8()).constData());

    default:
        emit errorOccur("NodeIdType is error.");
        qDebug() << "NodeIdType is error.";
        return UA_NodeId();
    }
}

// 时间循环
void OPCUACli::loopEvents(){
    if(client)
        UA_Client_run_iterate(client, 0);
}

// 异步读取回调
void OPCUACli::asyncCallBackNoHandle(UA_Client *client, void *userdata, UA_UInt32 requestId, UA_StatusCode status, UA_DataValue *value){
    Q_UNUSED(client);   Q_UNUSED(requestId);   Q_UNUSED(status);

    if(!value->hasValue || !value->value.data){
        return ;
    }

    auto callbackFun = static_cast<std::function<void(UA_Variant)>*>(userdata);

    (*callbackFun)(value->value);
    delete callbackFun;
}

void OPCUACli::asyncCallBack(UA_Client *client, void *userdata, UA_UInt32 requestId, UA_StatusCode status, UA_DataValue *value){
    Q_UNUSED(client);   Q_UNUSED(requestId);   Q_UNUSED(status);

    userDataPack<bool>* pack = (userDataPack<bool>*)userdata;

    if(!value->hasValue || !value->value.data){
        delete pack;
        return ;
    }

    UA_Variant uaVariant = value->value;

    if((pack->dataType!=NOTYPE) && (!UA_Variant_hasScalarType(&uaVariant, &UA_TYPES[pack->dataType]))){
        delete pack;
        return ;
    }

    switch(uaVariant.type->typeKind){

    case BOOLEAN:{
        auto result = convertVariantToType<bool>(uaVariant);
        (((userDataPack<bool>*)userdata)->callback)(result, true);
        delete ((userDataPack<bool>*)userdata);
    }break;
    case SBYTE:{
        auto result = convertVariantToType<qint8>(uaVariant);
        (((userDataPack<qint8>*)userdata)->callback)(result, true);
        delete ((userDataPack<qint8>*)userdata);
    }break;
    case BYTE:{
        auto result = convertVariantToType<quint8>(uaVariant);
        (((userDataPack<quint8>*)userdata)->callback)(result, true);
        delete ((userDataPack<quint8>*)userdata);
    }break;
    case INT16:{
        auto result = convertVariantToType<qint16>(uaVariant);
        (((userDataPack<qint16>*)userdata)->callback)(result, true);
        delete ((userDataPack<qint16>*)userdata);
    }break;
    case UINT16:{
        auto result = convertVariantToType<quint16>(uaVariant);
        (((userDataPack<quint16>*)userdata)->callback)(result, true);
        delete ((userDataPack<quint16>*)userdata);
    }break;
    case INT32:{
        auto result = convertVariantToType<qint32>(uaVariant);
        (((userDataPack<qint32>*)userdata)->callback)(result, true);
        delete ((userDataPack<qint32>*)userdata);
    }break;
    case UINT32:{
        auto result = convertVariantToType<quint32>(uaVariant);
        (((userDataPack<quint32>*)userdata)->callback)(result, true);
        delete ((userDataPack<quint32>*)userdata);
    }break;
    case INT64:{
        auto result = convertVariantToType<qint64>(uaVariant);
        (((userDataPack<qint64>*)userdata)->callback)(result, true);
        delete ((userDataPack<qint64>*)userdata);
    }break;
    case UINT64:{
        auto result = convertVariantToType<quint64>(uaVariant);
        (((userDataPack<quint64>*)userdata)->callback)(result, true);
        delete ((userDataPack<quint64>*)userdata);
    }break;
    case FLOAT:{
        auto result = convertVariantToType<float>(uaVariant);
        (((userDataPack<float>*)userdata)->callback)(result, true);
        delete ((userDataPack<float>*)userdata);
    }break;
    case DOUBLE:{
        auto result = convertVariantToType<double>(uaVariant);
        (((userDataPack<double>*)userdata)->callback)(result, true);
        delete ((userDataPack<double>*)userdata);
    }break;
    case STRING:{
        auto result = convertVariantToType<QString>(uaVariant);
        (((userDataPack<QString>*)userdata)->callback)(result, true);
        delete ((userDataPack<QString>*)userdata);
    }break;
    case DATETIME:{
        auto result = convertVariantToType<QDateTime>(uaVariant);
        (((userDataPack<QDateTime>*)userdata)->callback)(result, true);
        delete ((userDataPack<QDateTime>*)userdata);
    }break;
    case GUID:{
        auto result = convertVariantToType<QUuid>(uaVariant);
        (((userDataPack<QUuid>*)userdata)->callback)(result, true);
        delete ((userDataPack<QUuid>*)userdata);
    }break;
    case BYTESTRING:{
        auto result = convertVariantToType<QByteArray>(uaVariant);
        (((userDataPack<QByteArray>*)userdata)->callback)(result, true);
        delete ((userDataPack<QByteArray>*)userdata);
    }break;
    case XMLELEMENT:
    case NODEID:
    case EXPANDEDNODEID:
    case STATUSCODE:
    case QUALIFIEDNAME:
    case LOCALIZEDTEXT:
    case EXTENSIONOBJECT:
    case DATAVALUE:
    case VARIANT:
    case DIAGNOSTICINFO:
    case DECIMAL:
    case ENUM:
    case STRUCTURE:
    case OPTSTRUCT:
    case UNION:
    case BITFIELDCLUSTER:
    default:{
        delete pack;
        qDebug()<<"未支持的数据类型，请自行添加";
    }break;
    }
}

// 订阅节点
bool OPCUACli::subscribeToNodeInfo(const uint16_t nsIndex, const QString& identifier, const NodeIdType nodeType, std::function<void(QVariant)> callback, double samplingInterval)
{
    UA_NodeId nodeId = setNodeId(nsIndex, identifier, nodeType);

    return subscribeToNodeId(nodeId, callback, samplingInterval);
    // quint32 usableSubId = getUsableSub();

    // if(!usableSubId){
    //     qDebug()<<"Failed to get a subscription.";
    //     emit errorOccur("Failed to get a subscription.");
    //     return false;
    // }


    // // 创建监控项
    // addMonitor(nodeId, callback, usableSubId);
    // return true;
}

bool OPCUACli::subscribeToNodeInfo(const uint16_t nsIndex, const QString& identifier, const NodeIdType nodeType, std::function<void(UA_Variant)> callback, double samplingInterval)
{
    UA_NodeId nodeId = setNodeId(nsIndex, identifier, nodeType);

    return subscribeToNodeId(nodeId, callback, samplingInterval);
    // quint32 usableSubId = getUsableSub();

    // if(!usableSubId){
    //     qDebug()<<"Failed to get a subscription.";
    //     emit errorOccur("Failed to get a subscription.");
    //     return false;
    // }

    // // 创建监控项
    // addMonitor(nodeId, callback, usableSubId);
    // return true;
}

bool OPCUACli::subscribeToNodeId(UA_NodeId &nodeId, std::function<void (QVariant)> callback, double samplingInterval)
{
    if(samplingInterval != -1)
        setSubMonSamplingInterval(samplingInterval);

    quint32 usableSubId = getUsableSub();

    if(!usableSubId){
        qDebug()<<"Failed to get a subscription.";
        emit errorOccur("Failed to get a subscription.");
        return false;
    }

    // 创建监控项
    addMonitor(nodeId, callback, usableSubId);
    return true;
}

bool OPCUACli::subscribeToNodeId(UA_NodeId &nodeId, std::function<void (UA_Variant)> callback, double samplingInterval)
{
    if(samplingInterval != -1)
        setSubMonSamplingInterval(samplingInterval);

    quint32 usableSubId = getUsableSub();

    if(!usableSubId){
        qDebug()<<"Failed to get a subscription.";
        emit errorOccur("Failed to get a subscription.");
        return false;
    }

    // 创建监控项
    addMonitor(nodeId, callback, usableSubId);
    return true;
}

void OPCUACli::deleteNodeIds(QVector<UA_NodeId> &nodes)
{
    for(auto& node : nodes){
        UA_NodeId_clear(&node);
    }
}

// 设置最大订阅监视数量
void OPCUACli::setMaxMonitorOnSubscription(quint32 value)
{
    maxMonitorOnSubscripiton = value;
}

// 添加新订阅
quint32 OPCUACli::addSubscription()
{
    // 创建订阅
    UA_CreateSubscriptionRequest request = UA_CreateSubscriptionRequest_default();
    request.requestedPublishingInterval = m_samplingInterval;
    UA_CreateSubscriptionResponse response = UA_Client_Subscriptions_create(client, request,
                                                                            nullptr, nullptr, nullptr);
    if (response.responseHeader.serviceResult != UA_STATUSCODE_GOOD) {
        qDebug() << "Failed to create subscription.";
        emit errorOccur("Failed to create subscription.");
        return 0;
    }

    subscriptionMap[response.subscriptionId] = QVector<quint32>();

    return response.subscriptionId;
}

// 添加新监视
quint32 OPCUACli::addMonitor(UA_NodeId &nodeId, std::function<void (QVariant)> callback, quint32 subId)
{
    UA_MonitoredItemCreateRequest monRequest = UA_MonitoredItemCreateRequest_default(nodeId);
    monRequest.requestedParameters.samplingInterval = m_samplingInterval;
    monRequest.requestedParameters.queueSize = 10;
    monRequest.requestedParameters.discardOldest = true;

    auto callbackFun = new std::function<void(QVariant)>(callback);

    UA_MonitoredItemCreateResult monResponse = UA_Client_MonitoredItems_createDataChange(
        client, subId, UA_TIMESTAMPSTORETURN_BOTH, monRequest, callbackFun,
        monitoredItemChanged, deleteMonitoredItemCallback);

    if (monResponse.statusCode != UA_STATUSCODE_GOOD) {
        qDebug() << "Failed to create monitored item with status code" << UA_StatusCode_name(monResponse.statusCode);
        emit errorOccur("Failed to create monitored item with status code");
        return 0;
    }

    // 添加监视到订阅记录    映射到节点ID
    addMonIdToSubMap(subId, monResponse.monitoredItemId);
    QString nodeString = convertNodeIdToString(nodeId);
    addSubMonIdToNodeMap(nodeString, subId, monResponse.monitoredItemId);
    return monResponse.monitoredItemId;
}

quint32 OPCUACli::addMonitor(UA_NodeId &nodeId, std::function<void (UA_Variant)> callback, quint32 subId)
{
    UA_MonitoredItemCreateRequest monRequest = UA_MonitoredItemCreateRequest_default(nodeId);
    monRequest.requestedParameters.samplingInterval = m_samplingInterval;
    monRequest.requestedParameters.queueSize = 10;
    monRequest.requestedParameters.discardOldest = true;

    auto callbackFun = new std::function<void(UA_Variant)>(callback);

    UA_MonitoredItemCreateResult monResponse = UA_Client_MonitoredItems_createDataChange(
        client, subId, UA_TIMESTAMPSTORETURN_BOTH, monRequest, callbackFun,
        monitoredItemChangedNoHandle, deleteMonitoredItemCallback);

    if (monResponse.statusCode != UA_STATUSCODE_GOOD) {
        qDebug() << "Failed to create monitored item with status code" << UA_StatusCode_name(monResponse.statusCode);
        emit errorOccur("Failed to create monitored item with status code");
        return 0;
    }

    // 添加监视到订阅记录    映射到节点ID
    addMonIdToSubMap(subId, monResponse.monitoredItemId);
    QString nodeString = convertNodeIdToString(nodeId);
    addSubMonIdToNodeMap(nodeString, subId, monResponse.monitoredItemId);
    return monResponse.monitoredItemId;
}

// 获取订阅中的监视数量
quint32 OPCUACli::getMonitorCount(quint32 subId)
{
    if (subscriptionMap.find(subId) != subscriptionMap.end()) {
        return subscriptionMap[subId].size();
    }
    return 0;
}

void OPCUACli::addSubMonIdToNodeMap(QString &nodeId, quint32 subId, quint32 monId)
{
    nodeIdToSubAndMonMap[nodeId][0] = subId;
    nodeIdToSubAndMonMap[nodeId][1] = monId;
}

// 添加监视到订阅的记录
void OPCUACli::addMonIdToSubMap(quint32 subId, quint32 monId)
{
    subscriptionMap[subId].append(monId);
}

// 获取可用的订阅
quint32 OPCUACli::getUsableSub()
{
    if(subscriptionMap.empty())
        goto ADDSub;

    for (const auto& pair : subscriptionMap) {
        if (pair.second.size() < maxMonitorOnSubscripiton) {
            // 返回第一个找到的键，其 QVector 大小小于 maxSize
            return pair.first;
        }
    }
ADDSub:
    return addSubscription();
}

quint32 OPCUACli::getMonIdByNodeId(QString& nodeId)
{
    return nodeIdToSubAndMonMap[nodeId][1];
}

quint32 OPCUACli::getSubIdByNodeId(QString& nodeId)
{
    return nodeIdToSubAndMonMap[nodeId][0];
}

QString OPCUACli::convertNodeIdToString(UA_NodeId &nodeId)
{
    QString nodeInfo;

    switch(nodeId.identifierType){

    case UA_NODEIDTYPE_NUMERIC:nodeInfo = QString::number(nodeId.namespaceIndex) + "-0-"  + QString::number(nodeId.identifier.numeric);break;
    case UA_NODEIDTYPE_STRING:nodeInfo = QString::number(nodeId.namespaceIndex) + "-1-"  + convertUAStringToQString(nodeId.identifier.string);break;
    case UA_NODEIDTYPE_GUID:nodeInfo = QString::number(nodeId.namespaceIndex) + "-2-"  + convertUAGuidToQString(nodeId.identifier.guid);break;
    case UA_NODEIDTYPE_BYTESTRING:nodeInfo = QString::number(nodeId.namespaceIndex) + "-3-"  + convertUAByteStringToQString(nodeId.identifier.byteString);break;
    }

    return nodeInfo;
}

// QString OPCUACli::getOneNodeIdKeyBySubId(quint32 subId)
// {
//     for (const auto &pair : nodeIdToSubAndMonMap) {
//         if (pair.second[0] == subId) {
//             return pair.first; // 返回找到的键
//         }
//     }
//     return QString(); // 如果没有找到匹配的项，返回空字符串
// }

quint32 OPCUACli::getSubIdByMonId(quint32 monId)
{
    for (const auto& pair : subscriptionMap) {
        const QVector<quint32>& monitors = pair.second;
        // 查找监视节点 ID 是否存在于当前 QVector 中
        if (monitors.contains(monId)) {
            return pair.first; // 返回找到的订阅 ID
        }
    }
    return 0; // 如果未找到，返回 0 或其他标识值
}

void OPCUACli::deleteMonitor(const uint16_t nsIndex, const QString &identifier, const NodeIdType nodeType)
{
    UA_NodeId nodeId = setNodeId(nsIndex, identifier, nodeType);
    QString nodeString = convertNodeIdToString(nodeId);
    quint32 monId = getMonIdByNodeId(nodeString);
    quint32 subId = getSubIdByMonId(monId);

    // 删除监视
    UA_StatusCode status = UA_Client_MonitoredItems_deleteSingle(client, subId, monId);
    if (status == UA_STATUSCODE_GOOD) {
        auto& items = subscriptionMap[subId];
        items.removeOne(monId); // 删除记录
    }
    nodeIdToSubAndMonMap.erase(nodeString);
}

void OPCUACli::deleteMonitorByNodeId(UA_NodeId &nodeId)
{
    QString nodeString = convertNodeIdToString(nodeId);
    quint32 monId = getMonIdByNodeId(nodeString);
    quint32 subId = getSubIdByMonId(monId);

    // 删除监视
    UA_StatusCode status = UA_Client_MonitoredItems_deleteSingle(client, subId, monId);
    if (status == UA_STATUSCODE_GOOD) {
        auto& items = subscriptionMap[subId];
        items.removeOne(monId); // 删除记录
    }
    nodeIdToSubAndMonMap.erase(nodeString);
}

// void OPCUACli::deleteMonitor(QString& nodeIdString)
// {
//     quint32 monId = getMonIdByNodeId(nodeIdString);
//     quint32 subId = getSubIdByMonId(monId);

//     // 删除监视
//     UA_StatusCode status = UA_Client_MonitoredItems_deleteSingle(client, subId, monId);
//     if (status == UA_STATUSCODE_GOOD) {
//         auto& items = subscriptionMap[subId];
//         items.removeOne(monId); // 删除记录
//     }
//     nodeIdToSubAndMonMap.erase(nodeIdString);
// }

// // 删除订阅
// bool OPCUACli::deleteSubscription(quint32 subId)
// {
//     while(true){
//         QString nodeString = getOneNodeIdKeyBySubId(subId);
//         if(nodeString.isEmpty())
//             break;
//         deleteMonitor(nodeString);
//     }

//     return UA_Client_Subscriptions_deleteSingle(client, subId); // 删除订阅
// }

void OPCUACli::setSubMonSamplingInterval(double samplingInterval)
{
    m_samplingInterval = samplingInterval;
}

void OPCUACli::browseNodeRecursive(QVector<UA_NodeId>& nodesTank, qint32 nsIndexLimit,
                                   QVector<UA_NodeClass> nodeClassGroup
                                   , UA_NodeId rootNode)
{
    UA_BrowseRequest bReq;
    UA_BrowseRequest_init(&bReq);
    bReq.requestedMaxReferencesPerNode = 0;
    bReq.nodesToBrowse = UA_BrowseDescription_new();
    bReq.nodesToBrowseSize = 1;
    bReq.nodesToBrowse[0].nodeId = rootNode;
    bReq.nodesToBrowse[0].resultMask = UA_BROWSERESULTMASK_ALL;

    UA_BrowseResponse bResp = UA_Client_Service_browse(client, bReq);
    for (size_t i = 0; i < bResp.resultsSize; ++i) {
        for (size_t j = 0; j < bResp.results[i].referencesSize; ++j) {
            UA_ReferenceDescription r = bResp.results[i].references[j];

            if(nsIndexLimit!=-1){
                if(r.nodeId.nodeId.namespaceIndex != nsIndexLimit)
                    continue;
            }

            if(nodeClassGroup.isEmpty())
                goto CONTINUE;
            for(auto& nodeClass : nodeClassGroup){
                if(r.nodeClass == nodeClass || nodeClass==UA_NODECLASS_UNSPECIFIED)
                    goto CONTINUE;
            }
            continue;

            CONTINUE:
            UA_NodeId childId;
            UA_NodeId_init(&childId);
            UA_NodeId_copy(&r.nodeId.nodeId, &childId);

            nodesTank.push_back(childId);
            qDebug() <<"Node Type:" << childId.identifierType << ", Namespace Index: " << childId.namespaceIndex;

            // 递归遍历
            browseNodeRecursive(nodesTank, nsIndexLimit, nodeClassGroup, childId);
        }
    }
    UA_BrowseResponse_clear(&bResp);
    UA_BrowseRequest_clear(&bReq);
}

// 读取数据
UA_Variant OPCUACli::readValue(const uint16_t nsIndex, const QString &identifier, const NodeIdType nodeType, const DataType dataType){
    if(!client){
        emit errorOccur("client is null.");
        qDebug() << "client is null.";
        return UA_Variant();
    }

    UA_NodeId nodeId = setNodeId(nsIndex, identifier, nodeType);

    UA_Variant value;
    UA_Variant_init(&value);

    if(UA_Client_readValueAttribute(client, nodeId, &value) == UA_STATUSCODE_GOOD){ // 读取数据
        if(dataType == NOTYPE || UA_Variant_hasScalarType(&value, &UA_TYPES[dataType])){
            UA_NodeId_clear(&nodeId);
            return value;   // 返回读取数据，需要用户使用完手动清除
        }else{
            qDebug() << "Type mismatch or not a scalar type.";
        }
    }else{
        qDebug() << "Failed to read the value.";
    }
    // 获取数据失败
    UA_NodeId_clear(&nodeId);
    UA_Variant_clear(&value);
    return UA_Variant();
}

bool OPCUACli::writeValue(const uint16_t nsIndex, const QString &identifier, const NodeIdType nodeType, UA_Variant &value) {
    if (!client) {
        qDebug() << "Client is null.";
        emit errorOccur("Client is null.");
        return false;
    }

    UA_NodeId nodeId = setNodeId(nsIndex, identifier, nodeType);

    UA_StatusCode status = UA_Client_writeValueAttribute(client, nodeId, &value);

    UA_NodeId_clear(&nodeId);
    UA_Variant_clear(&value);

    if (status != UA_STATUSCODE_GOOD) {
        qDebug() << "Failed to write the value.";
        emit errorOccur("Failed to write the value.");
        return false;
    }

    return true;
}

// 异步读取
void OPCUACli::readValueAsync(uint16_t nsIndex, const QString &identifier, NodeIdType nodeType, std::function<void (UA_Variant, bool)> callback, quint32 requestId){
    if(!client){
        emit errorOccur("client is null.");
        qDebug() << "client is null.";
        return ;
    }

    UA_NodeId nodeId = setNodeId(nsIndex, identifier, nodeType);

    auto callbackFun = new std::function<void(UA_Variant, bool)>(callback);

    UA_Client_readValueAttribute_async(client, nodeId, asyncCallBackNoHandle, callbackFun, &requestId);

    UA_NodeId_clear(&nodeId);
}

// 订阅回调函数
void OPCUACli::monitoredItemChangedNoHandle(UA_Client *client, UA_UInt32 subId, void *subContext, UA_UInt32 monId, void *monContext, UA_DataValue *value){
    Q_UNUSED(client);
    Q_UNUSED(subId);
    Q_UNUSED(subContext);
    Q_UNUSED(monId);

    if (value->hasValue && value->value.data != nullptr) {
        auto callback = static_cast<std::function<void(UA_Variant)> *>(monContext);
        (*callback)(value->value);
        delete callback;
    }
}

void OPCUACli::monitoredItemChanged(UA_Client *client, UA_UInt32 subId, void *subContext, UA_UInt32 monId, void *monContext, UA_DataValue *value)
{
    Q_UNUSED(client);
    Q_UNUSED(subId);
    Q_UNUSED(subContext);
    Q_UNUSED(monId);

    if (value->hasValue && value->value.data != nullptr) {
        auto callback = static_cast<std::function<void(QVariant)> *>(monContext);
        quint32 type = value->value.type->typeKind;
        UA_Variant& uaValue = value->value;

        QVariant qVariantValue;
        switch (type){
        case UA_TYPES_FLOAT:
            qVariantValue = QVariant::fromValue(convertVariantToType<float>(uaValue));
            break;
        case UA_TYPES_INT32:
            qVariantValue = QVariant::fromValue(convertVariantToType<qint32>(uaValue));
            break;
        case UA_TYPES_UINT32:
            qVariantValue = QVariant::fromValue(convertVariantToType<quint32>(uaValue));
            break;
        case UA_TYPES_BOOLEAN:
            qVariantValue = QVariant::fromValue(convertVariantToType<bool>(uaValue));
            break;
        case UA_TYPES_DOUBLE:
            qVariantValue = QVariant::fromValue(convertVariantToType<double>(uaValue));
            break;
        case UA_TYPES_STRING:
            qVariantValue = QVariant::fromValue(convertVariantToType<QString>(uaValue));
            break;
        case UA_TYPES_BYTESTRING:
            qVariantValue = QVariant::fromValue(convertVariantToType<QByteArray>(uaValue).toHex());
            break;
        case UA_TYPES_DATETIME:
            qVariantValue = QVariant::fromValue(convertVariantToType<QDateTime>(uaValue));
            break;
        case UA_TYPES_GUID:
            qVariantValue = QVariant::fromValue(convertVariantToType<QUuid>(uaValue));
            break;
            // 用户可自定义添加数据类型
        default:
            qVariantValue = QVariant();
            break;
        }
        (*callback)(qVariantValue);
    }
}

// 删除监视回调
void OPCUACli::deleteMonitoredItemCallback(UA_Client *client, UA_UInt32 subId, void *subContext, UA_UInt32 monId, void *monContext)
{
    Q_UNUSED(client);
    Q_UNUSED(subId);
    Q_UNUSED(subContext);
    Q_UNUSED(monId);

    // 删除用户回调函数
    auto callback = static_cast<std::function<void(QVariant)>*>(monContext);

    delete callback;
}

void OPCUACli::startLoop(){

    timer->start(10);
}

void OPCUACli::stopLoop(){
    timer->stop();
}



UA_Guid OPC::stringToGuid(const QString &guidStr) {
    auto parts = guidStr.split("-");
    if (parts.length() < 5) return UA_Guid{0, 0, 0, {0}};

    UA_Guid tempGuid;
    tempGuid.data1 = parts[0].toUInt(nullptr, 16);
    tempGuid.data2 = parts[1].toUShort(nullptr, 16);
    tempGuid.data3 = parts[2].toUShort(nullptr, 16);

    // 处理data4的前两个字节
    QString data4Part1 = parts[3];
    if (data4Part1.length() >= 4) {  // 需要确保有足够的字符来转换
        tempGuid.data4[0] = data4Part1.mid(0, 2).toUShort(nullptr, 16);
        tempGuid.data4[1] = data4Part1.mid(2, 2).toUShort(nullptr, 16);
    }

    // 处理data4的后六个字节
    QString data4Part2 = parts[4];
    for (int i = 0; i < 6; i++) {
        if (i*2 < data4Part2.length() - 1) {  // 检查字符串长度以防越界
            QString byteStr = data4Part2.mid(i*2, 2);
            tempGuid.data4[i+2] = byteStr.toUShort(nullptr, 16);
        } else {
            tempGuid.data4[i+2] = 0;  // 如果没有足够的字符，则用0填充
        }
    }

    return tempGuid;
}

QString OPC::guidToString(UA_Guid guid)
{
    return QString("%1-%2-%3-%4-%5")
        .arg(guid.data1, 8, 16, QLatin1Char('0'))
        .arg(guid.data2, 4, 16, QLatin1Char('0'))
        .arg(guid.data3, 4, 16, QLatin1Char('0'))
        .arg((quint16)guid.data4[0], 4, 16, QLatin1Char('0'))
        .arg((quint16)guid.data4[1], 4, 16, QLatin1Char('0'))
        .arg((quint16)guid.data4[2], 4, 16, QLatin1Char('0'))
        .arg((quint16)guid.data4[3], 4, 16, QLatin1Char('0'))
        .arg((quint16)guid.data4[4], 4, 16, QLatin1Char('0'))
        .arg((quint16)guid.data4[5], 4, 16, QLatin1Char('0'))
        .arg((quint16)guid.data4[6], 4, 16, QLatin1Char('0'))
        .arg((quint16)guid.data4[7], 4, 16, QLatin1Char('0'));
}











