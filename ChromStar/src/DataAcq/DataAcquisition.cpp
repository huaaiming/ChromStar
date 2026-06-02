// DataAcquisition.cpp : 数据采集接口实现
//

#include "../App/stdafx.h"
#include "DataAcquisition.h"
#include "SimulatorAcquisition.h"

IDataAcquisition* CDataAcquisitionFactory::Create(EDeviceType type)
{
    switch (type)
    {
    case DeviceSimulator:
        return new CSimulatorAcquisition();
        
    case DeviceADCard:
        // TODO: return new CADCardAcquisition();
        return new CSimulatorAcquisition();  // 暂时使用模拟器
        
    case DeviceSerial:
        // TODO: return new CSerialAcquisition();
        return new CSimulatorAcquisition();
        
    case DeviceNetwork:
        // TODO: return new CNetworkAcquisition();
        return new CSimulatorAcquisition();
        
    default:
        return new CSimulatorAcquisition();
    }
}

void CDataAcquisitionFactory::Destroy(IDataAcquisition* pDevice)
{
    if (pDevice)
    {
        pDevice->Shutdown();
        delete pDevice;
    }
}
