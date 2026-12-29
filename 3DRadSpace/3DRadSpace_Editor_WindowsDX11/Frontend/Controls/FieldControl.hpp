#pragma once
#include "IControl.hpp"
#include <functional>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

template<typename T>
class FieldControl : public IControl
{
	std::vector<HWND> _windows;
	std::vector<std::unique_ptr<IControl>> _controls;
	std::function<T()> _readValue;
public:
	FieldControl(HWND owner, HINSTANCE hInstance, std::function<T()> readValue) :
		IControl(owner, hInstance),
		_readValue(std::move(readValue))
	{
	}

	void AddWindow(HWND controlWindow)
	{
		if (controlWindow != nullptr)
			_windows.push_back(controlWindow);
	}

	const std::vector<HWND>& GetWindows() const noexcept
	{
		return _windows;
	}

	void AddControl(std::unique_ptr<IControl> control)
	{
		if (control == nullptr)
			throw std::invalid_argument("FieldControl cannot own a null control.");

		_controls.push_back(std::move(control));
	}

	T GetValue() const
	{
		if (!_readValue)
			throw std::logic_error("FieldControl has no value reader.");

		return _readValue();
	}

	void HandleClick(HWND clickedWindow) override
	{
		for (auto& control : _controls)
			control->HandleClick(clickedWindow);
	}
};
