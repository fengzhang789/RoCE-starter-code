#include <iostream>
#include <infiniband/verbs.h>

using namespace std;

constexpr size_t BUFFER_SIZE = 1024;
constexpr size_t CQ_SIZE = 128;

class ibv_qp_init_attr_builder {
private:
	ibv_qp_init_attr obj;

public:
	// ctor
	ibv_qp_init_attr_builder() : obj{} {}
	
	ibv_qp_init_attr_builder with_qp_context(void* qp_context) {
		obj.qp_context = qp_context;
		return *this;
	}

	ibv_qp_init_attr_builder with_send_cq(ibv_cq* send_cq) {
		obj.send_cq = send_cq;
		return *this;
	}

	ibv_qp_init_attr_builder with_recv_cq(ibv_cq* recv_cq) {
		obj.recv_cq = recv_cq;
		return *this;
	}

	ibv_qp_init_attr_builder with_srq(ibv_srq* srq) {
		obj.srq = srq;
		return *this;
	}

	ibv_qp_init_attr_builder with_cap(ibv_qp_cap cap) {
		obj.cap = cap;
		return *this;
	}

	ibv_qp_init_attr_builder with_qp_type(ibv_qp_type qp_type) {
		obj.qp_type = qp_type;
		return *this;
	}

	ibv_qp_init_attr_builder with_sq_sig_all(int sq_sig_all) {
		obj.sq_sig_all = sq_sig_all;
		return *this;
	}

	ibv_qp_init_attr build() const {
		return obj;
	}
};

int main() {
	auto num_devices = 0;
	auto status = 0;

	// get RDMA capable devices
	ibv_device** devices = ibv_get_device_list(&num_devices);
	cout << "Number of devices: " << num_devices << endl;
	if (num_devices < 0) {
		cerr << "ERROR: no devices capable of RDMA in ibv_get_device_list" << endl;
		return 1;
	}

	ibv_context* context = ibv_open_device(devices[0]);		// grab handle to device
	ibv_pd* pd = ibv_alloc_pd(context);				// obtain protection domain in order to do kernel bypass

	// allocate a buffer to use and register to pd
	void* buffer = ::operator new(BUFFER_SIZE);
	ibv_mr* mr = ibv_reg_mr(pd, buffer, BUFFER_SIZE, 
		IBV_ACCESS_LOCAL_WRITE | IBV_ACCESS_REMOTE_WRITE | IBV_ACCESS_REMOTE_READ);

	// completion queue for receiving and sending
	ibv_cq* cq = ibv_create_cq(context, CQ_SIZE, nullptr, nullptr, 0);

	// queue pair that uses the above cq
	ibv_qp_cap cap{};
	cap.max_send_wr     = 64;
	cap.max_recv_wr     = 64;
	cap.max_send_sge    = 1;
	cap.max_recv_sge    = 1;
	cap.max_inline_data = 64;

	ibv_qp_init_attr attr = ibv_qp_init_attr_builder()
		.with_qp_context(nullptr)
		.with_send_cq(cq)
		.with_recv_cq(cq)
		.with_srq(nullptr)
		.with_cap(cap)
		.with_qp_type(IBV_QPT_RC)
		.with_sq_sig_all(0)
		.build();

	ibv_qp* qp = ibv_create_qp(pd, &attr);

	cout << "Queue pair number: " << qp->qp_num << endl;
	cout << "Local key: " << mr->lkey << endl;
	cout << "Remote key: " << mr->rkey << endl;  

	// free resources
	status = ibv_destroy_qp(qp);
	if (status != 0) return 1;
	status = ibv_destroy_cq(cq);
	if (status != 0) return 1;
	status = ibv_dereg_mr(mr);
	if (status != 0) return 1;
	::operator delete(buffer);
	status = ibv_dealloc_pd(pd);
	if (status != 0) return 1;
	status = ibv_close_device(context);
	if (status != 0) return 1;
	ibv_free_device_list(devices);
	return 0;
}
