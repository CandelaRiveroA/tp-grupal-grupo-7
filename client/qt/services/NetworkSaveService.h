#pragma once

#include <thread>
#include "qt/services/SaveService.h"

class NetworkSaveService : public SaveService {
    Q_OBJECT
public:
    explicit NetworkSaveService(QObject* parent = nullptr);
    ~NetworkSaveService() override;
    void requestSaves(const std::string& username) override;
    void deleteSave(std::uint32_t saveId) override;
    bool canDelete() const override { return false; }
private:
    std::thread worker_;
};
