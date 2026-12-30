// Время шести ударов задаёт сам дубль. Сделанную без опоры паузу
// оставляем слышимой, но укладываем даже долгую остановку в такт записи.
#pragma once
namespace PosadkaSteps
{
constexpr int FootMs(int Index,unsigned Late)
{
    return 920+760*Index+((Late & (1u<<Index)) ? 165:0);
}
}
