I18n.locale = :es
project = Project.joins(:enabled_modules).where(enabled_modules: {name: 'estimates'}).where(active: true).first
project ||= Project.find_by(identifier: 'cmeducativa')
raise 'No project found' unless project
user = User.where(admin: true, status: 1).first
raise 'No active admin found' unless user
User.current = user
puts "Modules: #{project.enabled_module_names.join(',')}"
puts "Manage allowed: #{user.allowed_in_project?(:manage_estimates,project)}"
controller = Costos::EstimatesController.new
controller.set_request!(ActionDispatch::TestRequest.create)
controller.set_response!(ActionDispatch::TestResponse.new)
controller.instance_variable_set(:@project, project)
html = controller.render_to_string(partial: 'costos/estimates/list/header', locals: {stats: {count: 1}})
info = controller.render_to_string(partial: 'costos/estimates/list/info')
puts "Header rendered: #{html.include?('data-est-new-open')}"
puts "Cards rendered: #{info.scan('est-shortcut--').length}"
File.write('/tmp/costos-rendered.html', '<div class="est-page">'+html+info+'</div>')
