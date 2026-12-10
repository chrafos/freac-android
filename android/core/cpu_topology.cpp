#include "cpu_topology.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <sched.h>
#include <unistd.h>

namespace
{
	bool ReadSysfsInt(const char *path, long &outValue)
	{
		FILE *f = std::fopen(path, "r");
		if (!f) return false;

		long v = 0;
		const bool ok = (std::fscanf(f, "%ld", &v) == 1);
		std::fclose(f);

		if (ok) outValue = v;
		return ok;
	}

	freac::AndroidCpuTopology::CoreClusterInfo ProbeTopology()
	{
		freac::AndroidCpuTopology::CoreClusterInfo info;
		info.totalOnlineCores = static_cast<int>(sysconf(_SC_NPROCESSORS_ONLN));
		if (info.totalOnlineCores < 1) info.totalOnlineCores = 1;
		info.isHeterogeneous = false;

		struct CoreMetric
		{
			int	 cpu;
			long	 score;
		};

		std::vector<CoreMetric> metrics;
		long minScore = -1;
		long maxScore = -1;

		for (int cpu = 0; cpu < 128; cpu++)
		{
			char onlinePath[128];
			std::snprintf(onlinePath, sizeof(onlinePath), "/sys/devices/system/cpu/cpu%d/online", cpu);

			long online = 1;
			if (cpu > 0)
			{
				if (!ReadSysfsInt(onlinePath, online))
				{
					char capCheck[128];
					std::snprintf(capCheck, sizeof(capCheck), "/sys/devices/system/cpu/cpu%d/cpufreq/cpuinfo_max_freq", cpu);
					long dummy = 0;
					if (!ReadSysfsInt(capCheck, dummy)) break;
				}
			}

			if (online == 0) continue;

			long freq = 0;
			long cap  = 0;

			char freqPath[128];
			char capPath[128];
			std::snprintf(freqPath, sizeof(freqPath), "/sys/devices/system/cpu/cpu%d/cpufreq/cpuinfo_max_freq", cpu);
			std::snprintf(capPath, sizeof(capPath), "/sys/devices/system/cpu/cpu%d/cpu_capacity", cpu);

			const bool hasFreq = ReadSysfsInt(freqPath, freq) && freq > 0;
			const bool hasCap  = ReadSysfsInt(capPath, cap) && cap > 0;

			if (!hasFreq && !hasCap) continue;

			const long score = hasFreq ? freq : cap;
			metrics.push_back({ cpu, score });

			if (minScore < 0 || score < minScore) minScore = score;
			if (maxScore < 0 || score > maxScore) maxScore = score;
		}

		if (metrics.empty() || minScore == maxScore)
		{
			for (int cpu = 0; cpu < info.totalOnlineCores; cpu++)
			{
				info.performanceCores.push_back(cpu);
			}
			return info;
		}

		info.isHeterogeneous = true;

		/* Group distinct frequency/capacity tiers (sorted descending).
		 */
		std::map<long, std::vector<int>, std::greater<long>> tiers;
		for (const auto &m : metrics)
		{
			tiers[m.score].push_back(m.cpu);
		}

		if (tiers.size() >= 3)
		{
			auto it = tiers.begin();
			info.primeCores = it->second;
			++it;
			info.performanceCores = it->second;
			++it;
			for (; it != tiers.end(); ++it)
			{
				info.efficiencyCores.insert(info.efficiencyCores.end(), it->second.begin(), it->second.end());
			}
		}
		else if (tiers.size() == 2)
		{
			auto it = tiers.begin();
			info.performanceCores = it->second;
			++it;
			info.efficiencyCores = it->second;
		}

		return info;
	}
};

const freac::AndroidCpuTopology::CoreClusterInfo &freac::AndroidCpuTopology::GetTopology()
{
	static CoreClusterInfo cached;
	static std::once_flag  once;

	std::call_once(once, []() { cached = ProbeTopology(); });

	return cached;
}

int freac::AndroidCpuTopology::GetOptimalWorkerCount()
{
	const CoreClusterInfo &topo = GetTopology();

	if (!topo.isHeterogeneous) return topo.totalOnlineCores;

	const int bigCount = static_cast<int>(topo.primeCores.size() + topo.performanceCores.size());
	if (bigCount > 0) return bigCount;

	return topo.totalOnlineCores;
}

bool freac::AndroidCpuTopology::PinCurrentThread(int workerIndex, bool backgroundEfficiencyOnly)
{
	const CoreClusterInfo &topo = GetTopology();

	std::vector<int> targetCores;

	if (backgroundEfficiencyOnly && !topo.efficiencyCores.empty())
	{
		targetCores = topo.efficiencyCores;
	}
	else if (topo.isHeterogeneous)
	{
		targetCores.insert(targetCores.end(), topo.primeCores.begin(), topo.primeCores.end());
		targetCores.insert(targetCores.end(), topo.performanceCores.begin(), topo.performanceCores.end());
	}

	if (targetCores.empty()) return false;

	cpu_set_t cpuset;
	CPU_ZERO(&cpuset);

	if (workerIndex >= 0 && topo.primeCores.size() + topo.performanceCores.size() > 1 && !backgroundEfficiencyOnly)
	{
		/* Pin to full Prime+Performance cluster mask so kernel scheduler balances
		 * thermal throttling across big cores without migrating to slow LITTLE cores.
		 */
		for (int cpu : targetCores)
		{
			if (cpu >= 0 && cpu < CPU_SETSIZE) CPU_SET(cpu, &cpuset);
		}
	}
	else
	{
		for (int cpu : targetCores)
		{
			if (cpu >= 0 && cpu < CPU_SETSIZE) CPU_SET(cpu, &cpuset);
		}
	}

	return (sched_setaffinity(0, sizeof(cpuset), &cpuset) == 0);
}
