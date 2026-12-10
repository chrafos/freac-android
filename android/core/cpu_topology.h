#ifndef H_ANDROID_CPU_TOPOLOGY
#define H_ANDROID_CPU_TOPOLOGY

#include <stdint.h>
#include <vector>

namespace freac
{
	namespace AndroidCpuTopology
	{
		struct CoreClusterInfo
		{
			std::vector<int>	 primeCores;
			std::vector<int>	 performanceCores;
			std::vector<int>	 efficiencyCores;
			int			 totalOnlineCores;
			bool			 isHeterogeneous;
		};

		/* Detects big.LITTLE / tri-cluster core topology via sysfs
		 * cpuinfo_max_freq & cpu_capacity (graceful fallback on SELinux-restricted devices).
		 */
		const CoreClusterInfo	&GetTopology();

		/* Recommended parallel worker count for CPU::GetNumCores() / Auto threads:
		 * prefers Prime + Performance cores on heterogeneous SoCs (clamped >= 1),
		 * falling back to online cores if topology cannot be read.
		 */
		int			 GetOptimalWorkerCount();

		/* Pins the calling thread to the appropriate core mask for workerIndex:
		 * - Heavy / Foreground jobs: Prime + Performance cluster (if available),
		 *   else all online cores.
		 * - Background / Efficiency mode: Efficiency cores only (if available).
		 */
		bool			 PinCurrentThread(int workerIndex, bool backgroundEfficiencyOnly = false);
	};
};

#endif
