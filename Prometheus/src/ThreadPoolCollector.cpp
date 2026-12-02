//
// ThreadPoolCollector.cpp
//
// Library: Prometheus
// Package: Collectors
// Module:  ThreadPoolCollector
//
// Copyright (c) 2022, Applied Informatics Software Engineering GmbH.
// and Contributors.
//
// SPDX-License-Identifier:	BSL-1.0
//


#include "Poco/Prometheus/ThreadPoolCollector.h"
#include "Poco/Prometheus/Exporter.h"
#include "Poco/Ascii.h"
#include <array>
#include <cstddef>
#include <span>
#include <vector>


using namespace std::string_literals;


namespace Poco::Prometheus {


const std::string ThreadPoolCollector::NAME_PREFIX{"poco_threadpool"s};


ThreadPoolCollector::ThreadPoolCollector():
	Collector(NAME_PREFIX, nullptr),
	_labelValues{"default"s},
	_threadPool(Poco::ThreadPool::defaultPool())
{
	buildMetrics();
	Registry::defaultRegistry().registerCollector(this);
}


ThreadPoolCollector::ThreadPoolCollector(const Poco::ThreadPool& threadPool):
	Collector(collectorName(threadPool.name()), nullptr),
	_labelValues{threadPool.name()},
	_threadPool(threadPool)
{
	buildMetrics();
	Registry::defaultRegistry().registerCollector(this);
}


ThreadPoolCollector::ThreadPoolCollector(const std::string& name, const Poco::ThreadPool& threadPool, Registry* pRegistry):
	Collector(collectorName(name), nullptr),
	_labelValues{name},
	_threadPool(threadPool)
{
	buildMetrics();
	if (pRegistry != nullptr) pRegistry->registerCollector(this);
}


ThreadPoolCollector::~ThreadPoolCollector()
{
	unregister();
}


void ThreadPoolCollector::exportTo(Exporter& exporter) const
{
	const std::array pools{this};
	exportPools(exporter, pools);
}


void ThreadPoolCollector::exportPools(Exporter& exporter, std::span<const ThreadPoolCollector* const> pools)
{
	const std::vector<std::string> labelNames{"name"s};
	for (std::size_t i = 0; i < pools.front()->_metrics.size(); ++i)
	{
		exporter.writeHeader(*pools.front()->_metrics[i]);
		for (const auto* pPool: pools)
		{
			const auto& metric = *pPool->_metrics[i];
			exporter.writeSample(metric, labelNames, pPool->_labelValues, metric.value(), 0);
		}
	}
}


void ThreadPoolCollector::buildMetrics()
{
	const Poco::ThreadPool& threadPool = _threadPool;

	_metrics.push_back(std::make_unique<CallbackIntGauge>(
		NAME_PREFIX + "_max_threads"s,
		"Maximum number of threads available in the thread pool (capacity)"s,
		nullptr,
		[&threadPool]()
		{
			return threadPool.capacity();
		}));

	_metrics.push_back(std::make_unique<CallbackIntGauge>(
		NAME_PREFIX + "_used_threads"s,
		"Number of currently used threads"s,
		nullptr,
		[&threadPool]()
		{
			return threadPool.used();
		}));

	_metrics.push_back(std::make_unique<CallbackIntGauge>(
		NAME_PREFIX + "_allocated_threads"s,
		"Number of currently allocated threads"s,
		nullptr,
		[&threadPool]()
		{
			return threadPool.allocated();
		}));
}


std::string ThreadPoolCollector::collectorName(const std::string& threadPoolName)
{
	std::string result(NAME_PREFIX);
	if (!threadPoolName.empty())
	{
		result += '_';
		for (const char c: threadPoolName)
		{
			if (Poco::Ascii::isAlphaNumeric(c) || c == '_')
				result += c;
			else
				result += '_';
		}
	}
	return result;
}


} // namespace Poco::Prometheus
